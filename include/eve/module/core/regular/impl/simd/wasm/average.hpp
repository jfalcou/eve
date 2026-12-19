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
  template<unsigned_scalar_value T, width_type N, callable_options O>
  wide<T, N> average_(EVE_REQUIRES(simd128_), O const& opts, wide<T, N> const& v0, wide<T, N> const& v1) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    constexpr auto c = categorize<wide<T, N>>();

    if      constexpr( !O::contains(upper)     ) return average.behavior(cpu_ {}, opts, v0, v1);
    else if constexpr( c == category::uint16x8 ) return wasm_u16x8_avgr(v0, v1);
    else if constexpr( c == category::uint8x16 ) return wasm_u8x16_avgr(v0, v1);
    else return average.behavior(cpu_ {}, opts, v0, v1);
  }
}
