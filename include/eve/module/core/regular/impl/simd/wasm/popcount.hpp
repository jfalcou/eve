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
  wide<T, N> popcount_(EVE_REQUIRES(simd128_), O const& o, wide<T, N> v) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    if constexpr( sizeof(T) == 8 ) return popcount.behavior(cpu_ {}, o, v);
    else
    {
      auto const c8 = wasm_i8x16_popcnt(v);
      if      constexpr( sizeof(T) == 1 ) return c8;
      else if constexpr( sizeof(T) == 2 ) return wasm_u16x8_extadd_pairwise_u8x16(c8);
      else if constexpr( sizeof(T) == 4 )
        return wasm_u32x4_extadd_pairwise_u16x8(wasm_u16x8_extadd_pairwise_u8x16(c8));
    }
  }
}
