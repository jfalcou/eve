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
  template<callable_options O, arithmetic_scalar_value T, width_type N>
  wide<T, N> sub_(EVE_REQUIRES(simd128_), O const& opts, wide<T, N> a, wide<T, N> b) noexcept
    requires (wasm_abi<abi_t<T, N>> && !O::contains_any(mod, widen))
  {
    constexpr auto c = categorize<wide<T, N>>();

    if constexpr( O::contains(left) )
      return sub[opts.drop(left)](b, a);
    else if constexpr( O::contains_any(lower, upper) && floating_value<T> )
      return sub.behavior(cpu_ {}, opts, a, b);
    else if constexpr( O::contains(saturated) && std::integral<T> )
    {
      if      constexpr( c == category::int16x8  ) return wasm_i16x8_sub_sat(a, b);
      else if constexpr( c == category::int8x16  ) return wasm_i8x16_sub_sat(a, b);
      else if constexpr( c == category::uint16x8 ) return wasm_u16x8_sub_sat(a, b);
      else if constexpr( c == category::uint8x16 ) return wasm_u8x16_sub_sat(a, b);
      else return sub.behavior(cpu_ {}, opts, a, b);
    }
    else if constexpr( c == category::float64x2 ) return wasm_f64x2_sub(a, b);
    else if constexpr( c == category::float32x4 ) return wasm_f32x4_sub(a, b);
    else if constexpr( c == category::int64x2   ) return wasm_i64x2_sub(a, b);
    else if constexpr( c == category::int32x4   ) return wasm_i32x4_sub(a, b);
    else if constexpr( c == category::int16x8   ) return wasm_i16x8_sub(a, b);
    else if constexpr( c == category::int8x16   ) return wasm_i8x16_sub(a, b);
    else if constexpr( c == category::uint64x2  ) return wasm_i64x2_sub(a, b);
    else if constexpr( c == category::uint32x4  ) return wasm_i32x4_sub(a, b);
    else if constexpr( c == category::uint16x8  ) return wasm_i16x8_sub(a, b);
    else if constexpr( c == category::uint8x16  ) return wasm_i8x16_sub(a, b);
  }
}
