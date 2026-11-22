//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/wide_forward.hpp>
#include <eve/concept/vectorizable.hpp>
#include <eve/concept/vectorized.hpp>
#include <eve/concept/translation.hpp>
#include <eve/traits/is_logical.hpp>
#include <eve/traits/element_type.hpp>

#include <concepts>
#include <type_traits>

EVE_NAMESPACE
{
  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept value
  //! @brief The concept `value<T>` is satisfied if and only if T satisfies
  //! either `eve::scalar_value` or `eve::simd_value`.
  //!
  //! @groupheader{Examples}
  //! - `eve::logical<eve::wide<char>>`
  //! - `float`
  //! - `eve::wide<std::uint64_t>`
  //! - `eve::wide<int, 1>`
  //================================================================================================
  template<typename T> concept value                 = simd_value<T> || scalar_value<T>;
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept integral_value
  //! @brief The concept `integral_value<T>` is satisfied if and only if T satisfies
  //! `eve::value` and the element type satisfies `std::integral`
  //!
  //! @groupheader{Examples}
  //! - `eve::wide<char>`
  //! - `int`
  //! - `eve::wide<int, 1>`
  //================================================================================================
  template<typename T> concept integral_value        = value<T> && _::integral_translated<translated_element_type_t<T>>;
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept signed_value
  //! @brief The concept `signed_value<T>` is satisfied if and only if T satisfies
  //! `eve::value` and the element type satisfies `std::is_signed`
  //!
  //! @groupheader{Examples}
  //! - `eve::wide<char>`
  //! - `float`
  //! - `eve::wide<int, 1>`
  //================================================================================================
  template<typename T> concept signed_value          = value<T> && _::signed_translated<translated_element_type_t<T>>;
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept unsigned_value
  //! @brief The concept `unsigned_value<T>` is satisfied if and only if T satisfies
  //! `eve::value` and the element type satisfies `std::unsigned_integral`
  //!
  //! @groupheader{Examples}
  //! - `unsigned int`
  //! - `eve::wide<std::uint8_t, 1>`
  //================================================================================================
  template<typename T> concept unsigned_value        = value<T> && _::unsigned_translated<translated_element_type_t<T>>;
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept signed_integral_value
  //! @brief The concept `signed_integral_value<T>` is satisfied if and only if T satisfies
  //! `eve::value` and the element type satisfies `std::signed_integral`
  //!
  //! @groupheader{Examples}
  //! - `short int`
  //! - `eve::wide<int, 1>`
  //================================================================================================
  template<typename T> concept signed_integral_value = value<T> && _::signed_integral_translated<translated_element_type_t<T>>;
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept floating_value
  //! @brief The concept `floating_value<T>` is satisfied if and only if T satisfies
  //! `eve::value` and the element type satisfies `std::floating_point`
  //!
  //! @groupheader{Examples}
  //! - `double`
  //! - `eve::wide<float, 1>`
  //================================================================================================
  template<typename T> concept floating_value = value<T> && _::floating_translated<translated_element_type_t<T>>;
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept is_logical
  //! @brief The concept `is_logical<T>` is satisfied if and only if T is a `eve::logical`
  //! specialization, ignoring cv-qualifiers and references
  //!
  //! @groupheader{Examples}
  //! - `eve::logical<eve::wide<char>>`
  //! - `eve::logical<double>`
  //================================================================================================
  template<typename T> concept is_logical            = _::is_logical<std::remove_cvref_t<T>>;
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept logical_value
  //! @brief The concept `logical_value<T>` is satisfied if and only if T satisfies
  //! `eve::value` and `eve::is_logical`
  //!
  //! @groupheader{Examples}
  //! - `eve::logical<eve::wide<char>>`
  //! - `eve::logical<double>`
  //================================================================================================
  template<typename T> concept logical_value         = value<T> && is_logical<T>;
  //================================================================================================
  //! @}
  //================================================================================================


  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept plain_value
  //! @brief The concept `plain_value<T>` is satisfied if and only if T satisfies
  //! `eve::plain_simd_value` or `eve::plain_scalar_value`.
  //!
  //! @groupheader{Examples}
  //! - `char`
  //! - `eve::wide<double>`
  //================================================================================================
  template<typename T> concept plain_value         = plain_simd_value<T> || plain_scalar_value<T>;
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept arithmetic_value
  //! @brief The concept `plain_value<T>` is satisfied if and only if T satisfies
  //! `eve::arithmetic_simd_value` or `eve::arithmetic_scalar_value`.
  //!
  //! @groupheader{Examples}
  //! - `int`
  //! - `eve::wide<double>`
  //! - `kumi::tuple<double, int>`
  //! - `eve::wide<kumi::tuple<double, int>>`
  //================================================================================================
  template <typename T>
  concept arithmetic_value = arithmetic_simd_value<T> || arithmetic_scalar_value<T>;
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept relaxed_logical_value
  //! @brief The concept `relaxed_logical_value<T>` is satisfied if and only if T is a
  //! boolean value or satisfies the `eve::logical_value` concept.
  //!
  //! @groupheader{Examples}
  //! - `eve::logical<char>`
  //! - `eve::logical<eve::wide<char>>`
  //! - `bool`
  //================================================================================================
  template <typename T>
  concept relaxed_logical_value = logical_value<T> || std::same_as<T, bool>;
  //================================================================================================
  //! @}
  //================================================================================================
}
