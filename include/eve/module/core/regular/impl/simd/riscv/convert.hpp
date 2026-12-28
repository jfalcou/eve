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
convert_impl(EVE_REQUIRES(rvv_), logical<In> v, as<logical<Out>> tgt) noexcept
{
  using out_t = as_wide_t<logical<Out>, width_v<In>>;
  using b_t   = rvv_m1_wide<std::uint8_t>;

  constexpr std::size_t shift = width_v<In> / 16;

  if constexpr( aggregated_abi<out_t> )
  {
    using h_t = logical<wide<element_type_t<In>, width_v<In> / 2>>;
    auto b    = rvv_simd_cast(v, as<b_t> {});
    auto lo   = rvv_simd_cast(b, as<h_t> {});
    auto hi   = rvv_simd_cast(b_t {__riscv_vslidedown(b, shift, __riscv_v_fixed_vlen / 8)}, as<h_t> {});
    return out_t {convert(lo, tgt), convert(hi, tgt)};
  }
  else if constexpr( aggregated_abi<In> )
  {
    auto lo = rvv_simd_cast(convert(v.slice(lower_), tgt), as<b_t> {});
    auto hi = rvv_simd_cast(convert(v.slice(upper_), tgt), as<b_t> {});
    return rvv_simd_cast(b_t {__riscv_vslideup(lo, hi, shift, __riscv_v_fixed_vlen / 8)}, as<out_t> {});
  }
  else return simd_cast(v, as<out_t> {});
}
}
