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
#include <eve/detail/intrinsic_wrappers/builtin_shufflevector.hpp>
#include <eve/forward.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, width_type N>
  wide<T, N> mul_(EVE_REQUIRES(simd128_), O const& opts, wide<T, N> a, wide<T, N> b) noexcept
    requires (wasm_abi<abi_t<T, N>> && !O::contains_any(mod, widen))
  {
    constexpr auto c = categorize<wide<T, N>>();

    if constexpr( (O::contains_any(lower, upper) && floating_value<T>) || (O::contains(saturated) && std::integral<T>) )
      return mul.behavior(cpu_ {}, opts, a, b);
    else if constexpr( c == category::float64x2 ) return wasm_f64x2_mul(a, b);
    else if constexpr( c == category::float32x4 ) return wasm_f32x4_mul(a, b);
    else if constexpr( c == category::int64x2   ) return wasm_i64x2_mul(a, b);
    else if constexpr( c == category::int32x4   ) return wasm_i32x4_mul(a, b);
    else if constexpr( c == category::int16x8   ) return wasm_i16x8_mul(a, b);
    else if constexpr( c == category::uint64x2  ) return wasm_i64x2_mul(a, b);
    else if constexpr( c == category::uint32x4  ) return wasm_i32x4_mul(a, b);
    else if constexpr( c == category::uint16x8  ) return wasm_i16x8_mul(a, b);
    else if constexpr( match(c, category::int8x16, category::uint8x16) )
    {
      constexpr auto low_bytes = [](std::ptrdiff_t i) { return 2 * i; };

      wide<T, N> const lo = wasm_i16x8_extmul_low_i8x16(a, b);

      if constexpr( N <= 8 )
        return wide<T, N>(builtin_shufflevector<low_bytes>(lo.storage(), lo.storage()));
      else
      {
        wide<T, N> const hi = wasm_i16x8_extmul_high_i8x16(a, b);
        return wide<T, N>(builtin_shufflevector<low_bytes>(lo.storage(), hi.storage()));
      }
    }
  }
}
