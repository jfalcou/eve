//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/as.hpp>
#include <eve/concept/value.hpp>
#include <eve/detail/category.hpp>
#include <eve/detail/function/bit_cast.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/detail/intrinsic_wrappers/riscv/rvv_utils.hpp>

EVE_NAMESPACE::_
{

template<value In, scalar_value Out>
 auto
convert_impl(EVE_REQUIRES(rvv_), logical<In> v, as<logical<Out>>) noexcept
{
  using out_t = as_wide_t<logical<Out>, width_v<In>>;
  using b_t   = rvv_m1_wide<std::uint8_t>;

  constexpr std::size_t shift = width_v<In> / 16;

  if constexpr( aggregated_abi<out_t> )
  {
    using h_t = logical<wide<Out, width_v<In> / 2>>;
    auto b    = rvv_simd_cast(v, as<b_t> {});
    return out_t {rvv_simd_cast(b, as<h_t> {}), rvv_simd_cast(b_t {__riscv_vslidedown(b, shift, b_t::size())}, as<h_t> {})};
  }
  else if constexpr( aggregated_abi<In> )
  {
    auto lo = rvv_simd_cast(v.slice(lower_), as<b_t> {});
    auto hi = rvv_simd_cast(v.slice(upper_), as<b_t> {});
    return rvv_simd_cast(b_t {__riscv_vslideup(lo, hi, shift, b_t::size())}, as<out_t> {});
  }
  else return simd_cast(v, as<out_t> {});
}
}
