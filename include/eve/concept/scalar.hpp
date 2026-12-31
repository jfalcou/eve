//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/deps/kumi.hpp>
#include <eve/detail/concepts.hpp>
#include <eve/detail/meta.hpp>
#include <eve/traits/translation.hpp>
#include <eve/concept/translation.hpp>
#include <eve/types/float16.hpp>
#include <eve/concept/range.hpp>

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>

EVE_NAMESPACE::_
{
  template<typename T>
  inline constexpr bool is_plain_v = !(std::same_as<T, bool> || std::same_as<T, long double>)
                                  &&  (std::is_floating_point_v<T> || std::is_integral_v<T> || std::same_as<T, eve::float16_t>);
}

EVE_NAMESPACE
{
template<typename Type> struct logical;

//==================================================================================================
//! @ingroup eve_simd_concepts
//! @{
//! @concept plain_scalar_value
//! @brief Specify that a type represents a plain scalar value
//! The concept `plain_scalar_value<T>` is satisfied if and only if the translation of T is an
//! instance of any non-bool, non-long double, arithmetic types.
//!
//! ## Example Types
//! - `float`
//! - `int`
//==================================================================================================
template<typename T>
concept plain_scalar_value = !_::is_wide_type_v<T> && _::is_plain_v<translate_t<T>>;
//================================================================================================
//! @}
//================================================================================================

//==================================================================================================
//! @ingroup eve_simd_concepts
//! @{
//! @concept logical_scalar_value
//! @brief Specify that a type represents a logical scalar value
//! The concept `logical_scalar_value<T>` is satisfied if and only if T is an instance of
//! eve::logical and its contents satisfy eve::plain_scalar_value
//!
//! ## Example Types
//! - `logical<float>`
//! - `logical<int>`
//==================================================================================================
template<typename T>
concept logical_scalar_value = _::instance_of<T, logical>
                               && plain_scalar_value<typename T::value_type>;
//================================================================================================
//! @}
//================================================================================================
}

EVE_NAMESPACE
{
  namespace _
  {
    template<typename T>
    inline constexpr bool scalar_element_v = is_plain_v<T> || logical_scalar_value<T>;

    template<typename T, typename Indexes>
    inline constexpr bool scalar_members_v = false;

    template<typename T, std::size_t... I>
    inline constexpr bool scalar_members_v<T, std::index_sequence<I...>> =
      (scalar_element_v<std::remove_cvref_t<kumi::element_t<I, T>>> && ...);

    template<eve::product_type T>
    inline constexpr bool scalar_element_v<T> = scalar_members_v<T, std::make_index_sequence<kumi::size_v<T>>>;
  }
//==================================================================================================
//! @ingroup eve_simd_concepts
//! @concept product_scalar_value
//! @brief Specify that a type represents a product type made of scalars
//! The concept `product_scalar_value<T>` is satisfied if and only if T is a eve::product_type
//! containing only @ref eve::plain_scalar_value or @ref eve::logical_scalar_value
//!
//! ## Example Types
//! - `kumi::tuple<float,int>`
//! - `kumi::tuple<logical<double>, std::uint8_t>`
//==================================================================================================
template<typename T>
concept product_scalar_value = !_::is_wide_type_v<T> && eve::product_type<T> && !_::range<T>
  && _::scalar_element_v<T>;

//==================================================================================================
//! @ingroup eve_simd_concepts
//! @concept arithmetic_scalar_value
//! @brief Specify that a type represents a type suitable for vectorization
//! The concept `arithmetic_scalar_value<T>` is satisfied if and only if T can be used as a base
//! type for @ref eve::wide , i.e it's either satisfying @ref eve::plain_scalar_value or
//! @ref eve::product_scalar_value.
//!
//! ## Example Types
//! - `kumi::tuple<float,int>`
//! - `logical<double>`
//! - `float`
//==================================================================================================
template<typename T>
concept arithmetic_scalar_value = plain_scalar_value<T> || product_scalar_value<T>;

//================================================================================================
//! @concept scalar_value
//! @brief Specify that a type represents a scalar value
//! The concept `scalar_value<T>` is satisfied if and only if T satisfies either
//! arithmetic_scalar_value or logical_scalar_value.
//!
//! @groupheader{Examples}
//! - `float`
//! - `logical<std::int32_t>`
//! - `kumi::tuple<double,std::int32_t>`
//================================================================================================
template<typename T>
concept scalar_value = arithmetic_scalar_value<T> || logical_scalar_value<T>;

//================================================================================================
//! @ingroup eve_simd_concepts
//! @{
//! @concept relaxed_logical_scalar_value
//! @brief The concept `relaxed_logical_scalar_value<T>` is satisfied if and only if T is a
//! boolean value or satisfies the `eve::logical_scalar_value` concept.
//!
//! @groupheader{Examples}
//! - `eve::logical<std::uint8_t>`
//! - `bool`
//================================================================================================
template <typename T>
concept relaxed_logical_scalar_value = logical_scalar_value<T> || std::same_as<T, bool>;
//================================================================================================
//! @}
//================================================================================================
}
