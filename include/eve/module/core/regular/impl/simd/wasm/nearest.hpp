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
  template<floating_scalar_value T, width_type N, callable_options O>
  wide<T, N> nearest_(EVE_REQUIRES(simd128_), O const&, wide<T, N> const& v) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    constexpr auto c = categorize<wide<T, N>>();

    if      constexpr( c == category::float64x2 ) return wasm_f64x2_nearest(v);
    else if constexpr( c == category::float32x4 ) return wasm_f32x4_nearest(v);
  }
}
