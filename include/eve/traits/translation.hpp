//==================================================================================================
/*
    EVE - Expressive Vector Engine
    Copyright : EVE Project Contributors
    SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/utility/as.hpp>
#include <eve/detail/traits.hpp>

#include <type_traits>
#include <concepts>
#include <array>

EVE_NAMESPACE
{
  //================================================================================================
  //! @brief Notifies EVE that a type is translatable and its translation target.
  //!
  //! By default, most EVE functions only work on fundamental types.
  //! Translation allows the user to specify that a custom type should be treated as one of the fundamental types when
  //! used in EVE.
  //!
  //! @tparam T The type to be translated
  //!
  //! Example:
  //! @code
  //! // Custom type that should be treated as an int
  //! struct MyInt { int value; };
  //!
  //! // Specialize translation_of to map MyInt to int in EVE
  //! template<>
  //! struct eve::translation_of<MyInt> { using type = int; };
  //! @endcode
  //!
  //! @note A translatable type's translation target can be a translatable type itself. In this case, EVE will
  //!       recursively resolve the translation until it reaches a fundamental type.
  //================================================================================================
  template <typename T>
  struct translation_of
  {
    using type = T;
  };

  //================================================================================================
  //! @brief Defines the requirements for a struct to be translatable.
  //!
  //! @tparam T The translation candidate type
  //!
  //! `T` must satisfy this concept in order to be safely used as a translatable type.
  //! `T` and its translation target must have the same size and alignment.
  //! `T` must be trivially copyable, and assignable to guarantee that scalar operations produce
  //! the same results as vectorized operations executed on values of `T` when observed as their translation targets.
  //!
  //! @note While `T` is not required to be trivially constructible, a constructor of `T` initializing it with anything
  //!       other than its default value, or having side-effects can lead to undefined or unexpected behavior when
  //!       used in vectorized operations. This also applies to the overload of any operator of `T` that is also
  //!       available for its translation target.
  //================================================================================================
  template <typename T>
  concept translatable_struct = std::is_trivially_copyable_v<T>
                              && std::is_trivially_assignable_v<T&, T>
                              && (sizeof(T) == sizeof(typename translation_of<T>::type))
                              && (alignof(T) == alignof(typename translation_of<T>::type));

  //================================================================================================
  //! @brief Determines if a type can be translated.
  //!
  //! @note This also covers non-translatable types as their translation target is themselves by default.
  //================================================================================================
  template <typename T>
  concept translatable = std::same_as<typename translation_of<T>::type, T>
                      || std::is_enum_v<T>
                      || translatable_struct<T>;

  //================================================================================================
  //! @brief A translatable type that declares its own translation target as a `translated_type` member.
  //================================================================================================
  template <typename T>
  concept has_translated_type = requires { typename T::translated_type; };

  //================================================================================================
  //! @brief A type whose translation target is itself, i.e. it does not need further translation.
  //================================================================================================
  template <typename T>
  concept self_translated = std::same_as<typename translation_of<T>::type, T>;

  namespace _
  {
    // The translated type of `T`, exposed as an extern variable trait (read it through `decltype`).
    //
    // Selection is done via partial specializations: a type declaring its own `translated_type`
    // member wins; otherwise the type is either its own final translation target, or we follow
    // its `translation_of<T>::type` chain until it maps to itself.
    //
    // The primary provides the required declaration of the variable template; the partial
    // specializations below drive the actual resolution for every `translatable` type.
    template<typename>
    extern undefined as_translated;

    // A type that declares its own translation target.
    template<has_translated_type T>
    extern typename T::translated_type as_translated<T>;

    // A type that translates to itself (already the final translation target). `void` is
    // excluded as it cannot be the type of an extern variable.
    template<self_translated T>
    requires (!has_translated_type<T> && !std::same_as<T, void>)
    extern T as_translated<T>;

    // Otherwise, follow the translation chain.
    template<typename T>
    requires (!has_translated_type<T> && !self_translated<T>)
    extern decltype(as_translated<typename translation_of<T>::type>) as_translated<T>;
  }

  //================================================================================================
  //! @brief Returns the final translated type of `T`.
  //!
  //! Recursively resolves the translation chain until reaching a fundamental type.
  //================================================================================================
  template <translatable T>
  using translate_t = decltype(_::as_translated<T>) ;

  // All enums are translatable into their underlying type by default.
  template <typename T>
  requires (std::is_enum_v<T>)
  struct translation_of<T>: std::underlying_type<T>
  { };

  // If `T` can be translated to `U`, then `std::array<T, N>` can be translated to `std::array<U, N>`.
  template <typename T, size_t N>
  struct translation_of<std::array<T, N>>
  {
    using type = std::array<translate_t<T>, N>;
  };
}
