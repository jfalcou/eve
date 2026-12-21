//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/wide_forward.hpp>
#include <eve/types/float16.hpp>
#include <eve/traits/translation.hpp>

#include <concepts>
#include <type_traits>

EVE_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_traits
  //! @{
  //!   @struct element_type
  //!   @brief Extracts the scalar part of a type
  //!
  //!   **Required header:** `#include <eve/traits/element_type.hpp>`
  //!
  //!   For a given type `T`, computes the type of its inner elements.
  //!
  //!   @tparam T Type to process
  //!
  //!   #### Member types
  //!
  //!   |Name   | Definition                           |
  //!   |:------|:-------------------------------------|
  //!   |`type` | The type of element contained in `T` |
  //!
  //!    <br/>
  //!    #### Helper types
  //!
  //!    @code{.cpp}
  //!    template<typename Type>
  //!    using element_type_t = typename element_type<Type>::type;
  //!    @endcode
  //! @}
  //================================================================================================
  template<typename T>
  struct element_type
  {
    using type = T;
  };

  template<typename T, auto S>       struct element_type<wide<T, S>> { using type = T; };

  template<typename T>
  struct element_type<logical<T>>     { using type = logical<typename element_type<T>::type>; };

  template<typename T>
  using element_type_t = typename element_type<std::remove_cvref_t<T>>::type;

  // Translate an element_type directly
  template <typename T>
  using translated_element_type_t = translate_t<element_type_t<T>>;
}

EVE_NAMESPACE::_
{

  template <typename T>
  concept integral_translated = std::integral<translated_element_type_t<T>>;

  template <typename T>
  concept signed_translated = std::is_signed_v<translated_element_type_t<T>>
                           || std::same_as<translated_element_type_t<T>, eve::float16_t>;

  template <typename T>
  concept unsigned_translated = std::unsigned_integral<translated_element_type_t<T>>;

  template <typename T>
  concept signed_integral_translated = std::signed_integral<translated_element_type_t<T>>;

  template <typename T>
  concept floating_translated = std::floating_point<translated_element_type_t<T>>
                             || std::same_as<translated_element_type_t<T>, eve::float16_t>;
}
