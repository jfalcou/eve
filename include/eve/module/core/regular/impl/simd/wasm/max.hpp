//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/abi.hpp>
#include <eve/detail/category.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/forward.hpp>

EVE_NAMESPACE::_
{
  template<arithmetic_scalar_value T, width_type N, callable_options O>
  wide<T, N> max_(EVE_REQUIRES(simd128_), O const& opts, wide<T, N> const& v0, wide<T, N> const& v1) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    constexpr auto c = categorize<wide<T, N>>();

    if      constexpr( O::contains_any(numeric, pedantic)              ) return max.behavior(cpu_ {}, opts, v0, v1);
    else if constexpr( match(c, category::int64x2, category::uint64x2) ) return max.behavior(cpu_ {}, opts, v0, v1);
    else if constexpr( c == category::float64x2                        ) return wasm_f64x2_pmax(v0, v1);
    else if constexpr( c == category::float32x4                        ) return wasm_f32x4_pmax(v0, v1);
    else if constexpr( c == category::int32x4                          ) return wasm_i32x4_max(v0, v1);
    else if constexpr( c == category::int16x8                          ) return wasm_i16x8_max(v0, v1);
    else if constexpr( c == category::int8x16                          ) return wasm_i8x16_max(v0, v1);
    else if constexpr( c == category::uint32x4                         ) return wasm_u32x4_max(v0, v1);
    else if constexpr( c == category::uint16x8                         ) return wasm_u16x8_max(v0, v1);
    else if constexpr( c == category::uint8x16                         ) return wasm_u8x16_max(v0, v1);
  }
}
