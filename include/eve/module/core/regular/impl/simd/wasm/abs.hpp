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
  wide<T, N> abs_(EVE_REQUIRES(simd128_), O const& opts, wide<T, N> const& v) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    constexpr auto c = categorize<wide<T, N>>();

    if      constexpr( O::contains(saturated)        ) return abs.behavior(cpu_ {}, opts, v);
    else if constexpr( match(c, category::unsigned_) ) return v;
    else if constexpr( c == category::float64x2      ) return wasm_f64x2_abs(v);
    else if constexpr( c == category::float32x4      ) return wasm_f32x4_abs(v);
    else if constexpr( c == category::int64x2        ) return wasm_i64x2_abs(v);
    else if constexpr( c == category::int32x4        ) return wasm_i32x4_abs(v);
    else if constexpr( c == category::int16x8        ) return wasm_i16x8_abs(v);
    else if constexpr( c == category::int8x16        ) return wasm_i8x16_abs(v);
  }
}
