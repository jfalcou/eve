//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/wide_forward.hpp>
#include <eve/concept/scalar.hpp>
#include <eve/detail/meta.hpp>
#include <eve/traits/element_type.hpp>

EVE_NAMESPACE
{
  namespace _
  {
    template<typename T>
    inline constexpr bool is_wide = false;

    template<arithmetic_scalar_value Type, width_type Width>
    inline constexpr bool is_wide<wide<Type, Width>> = true;

    template<typename T>
    inline constexpr bool is_wide_logical = false;

    template<arithmetic_scalar_value Type, width_type Width>
    inline constexpr bool is_wide_logical<logical<wide<Type, Width>>> = true;
  }

  template<typename T>
  concept arithmetic_simd_value = _::is_wide<std::remove_cvref_t<T>>;

  template<typename T>
  concept plain_simd_value =  arithmetic_simd_value<T> && plain_scalar_value<element_type_t<T>>;

  template<typename T>
  concept product_simd_value = arithmetic_simd_value<T> && eve::product_type<element_type_t<T>>;

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @concept logical_simd_value
  //! @brief Specify that a type represents a logical SIMD value.
  //! The concept `logical_simd_value<T>` is satisfied if and only if T is an instance of
  //! eve::logical and its contents satisfy eve::plain_simd_value
  //!
  //! ## Example Types
  //! - eve::logical<eve::wide<float>>
  //! - eve::logical<eve::wide<int, 2>>
  //================================================================================================
  template<typename T>
  concept logical_simd_value  =  _::is_wide_logical<std::remove_cvref_t<T>>;
  //================================================================================================
  //! @}
  //================================================================================================
}
