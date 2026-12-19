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
  template<callable_options O, floating_scalar_value T, width_type N>
  wide<T, N> div_(EVE_REQUIRES(simd128_), O const& opts, wide<T, N> a, wide<T, N> b) noexcept
    requires (wasm_abi<abi_t<T, N>> && !O::contains(mod))
  {
    constexpr auto c = categorize<wide<T, N>>();

    if constexpr( O::contains(left) )
      return div[opts.drop(left)](b, a);
    else if constexpr( O::contains_any(saturated, upper, lower) )
      return div.behavior(cpu_ {}, opts, a, b);
    else if constexpr( O::contains_any(toward_zero, upward, downward, to_nearest) )
      return round[opts](div(a, b));
    else if constexpr( c == category::float64x2 ) return wasm_f64x2_div(a, b);
    else if constexpr( c == category::float32x4 ) return wasm_f32x4_div(a, b);
  }
}
