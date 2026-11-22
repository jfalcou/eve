//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/traits/translation.hpp>
#include <eve/types/float16.hpp>

#include <concepts>
#include <type_traits>

EVE_NAMESPACE
{
  //==================================================================================================
  //! @concept has_plain_translation
  //! @{
  //! @brief Specify that a type can be translated to a plain scalar value.
  //! The concept `has_plain_translation<T>` is satisfied if and only if calling `translate_t<T>`
  //! returns a type that is different from `T`.
  //!
  //! ## Example Types
  //! - `std::byte`
  //==================================================================================================
  template <typename T>
  concept has_plain_translation = !std::same_as<translate_t<T>, T>;
  //==================================================================================================
  //! @}
  //==================================================================================================

  //==================================================================================================
  //! @concept has_plain_translation
  //! @{
  //! @brief Specify that a type can be translated into another type. That is, both types are part of the same
  //!        translation tree.
  //!
  //==================================================================================================
  template <typename Src, typename Dst>
  concept translatable_into = std::same_as<translate_t<Src>, translate_t<Dst>>;
  //==================================================================================================
  //! @}
  //==================================================================================================

  namespace _
  {
    // Central classification of an already-translated type `T` (`translate_t<T>` or
    // `translated_element_type_t<T>`). Translation is contagious, so all value/shape concepts
    // classify through these rather than repeating the `float16_t` special cases.

    // The translated type is an integral type.
    template <typename T>
    concept integral_translated = std::integral<T>;

    // The translated type is signed (or `float16_t`, which carries a sign bit).
    template <typename T>
    concept signed_translated = std::is_signed_v<T> || std::same_as<T, eve::float16_t>;

    // The translated type is unsigned.
    template <typename T>
    concept unsigned_translated = std::unsigned_integral<T>;

    // The translated type is a signed integral.
    template <typename T>
    concept signed_integral_translated = std::signed_integral<T>;

    // The translated type is floating point (or `float16_t`).
    template <typename T>
    concept floating_translated = std::floating_point<T> || std::same_as<T, eve::float16_t>;
  }
}
