//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/forward.hpp>

EVE_NAMESPACE::_
{
  template<unsigned_scalar_value T, width_type N, callable_options O>
  wide<T, N> popcount_(EVE_REQUIRES(simd128_), O const&, wide<T, N> v) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    auto c = wasm_i8x16_popcnt(v);
    if constexpr( sizeof(T) >= 2 ) c = wasm_u16x8_extadd_pairwise_u8x16(c);
    if constexpr( sizeof(T) >= 4 ) c = wasm_u32x4_extadd_pairwise_u16x8(c);
    if constexpr( sizeof(T) == 8 )
    {
      c = wasm_v128_and(wasm_i64x2_add(c, wasm_u64x2_shr(c, 32)), wasm_u64x2_const_splat(0xFF));
    }
    return c;
  }
}
