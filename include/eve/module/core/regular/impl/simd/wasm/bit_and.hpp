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
#include <eve/detail/implementation.hpp>
#include <eve/forward.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, width_type N>
  wide<T, N> bit_and_(EVE_REQUIRES(simd128_), O const&, wide<T, N> a, wide<T, N> b) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    return wasm_v128_and(a, b);
  }
}
