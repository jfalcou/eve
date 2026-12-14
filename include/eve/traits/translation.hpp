//==================================================================================================
/*
    EVE - Expressive Vector Engine
    Copyright : EVE Project Contributors
    SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/traits.hpp>
#include <eve/detail/concepts.hpp>

#include <type_traits>
#include <concepts>
#include <array>
#include <cstdint>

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

  namespace _
  {
    template <typename T>
    inline constexpr bool has_translated_type = requires { typename T::translated_type; };

    // The facts are computed once per type and select the specialisation, so no constraint is
    // checked on the specialisations themselves.
    template< typename T
            , bool Nested = has_translated_type<T>
            , bool Self   = std::is_same_v<typename translation_of<T>::type, T>
            , bool Enum   = std::is_enum_v<T>
            >
    extern std::type_identity<undefined> as_translated;

    template<typename T, bool Self, bool Enum>
    extern std::type_identity<typename T::translated_type> as_translated<T, true, Self, Enum>;

    template<typename T, bool Enum>
    extern std::type_identity<T> as_translated<T, false, true, Enum>;

    template<typename T>
    extern std::type_identity<typename translation_of<T>::type> as_translated<T, false, false, true>;

    template<typename T>
    extern decltype(as_translated<typename translation_of<T>::type>) as_translated<T, false, false, false>;
  }

  //================================================================================================
  //! @brief Returns the final translated type of `T`.
  //!
  //! Recursively resolves the translation chain until reaching a fundamental type.
  //================================================================================================
  template <translatable T>
  using translate_t = typename decltype(_::as_translated<T>)::type;

  // All enums are translatable into their underlying type by default.
  template <typename T>
  requires (std::is_enum_v<T>)
  struct translation_of<T>: std::underlying_type<T>
  { };

  template <>
  struct translation_of<char>
  {
    using type = _::conditional_t<std::is_signed_v<char>, std::int8_t, std::uint8_t>;
  };

  // If `T` can be translated to `U`, then `std::array<T, N>` can be translated to `std::array<U, N>`.
  template <typename T, size_t N>
  struct translation_of<std::array<T, N>>
  {
    using type = std::array<translate_t<T>, N>;
  };
}
