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
  template<typename T, width_type N, callable_options O>
  wide<T, N> if_else_(EVE_REQUIRES(simd128_),
                      O const&,
                      logical<wide<T, N>> m,
                      wide<T, N>          v0,
                      wide<T, N>          v1) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    return wasm_v128_bitselect(v0, v1, m);
  }

  template<typename T, width_type N, callable_options O>
  logical<wide<T, N>> if_else_(EVE_REQUIRES(simd128_),
                               O const&,
                               logical<wide<T, N>> m,
                               logical<wide<T, N>> v0,
                               logical<wide<T, N>> v1) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    return wasm_v128_bitselect(v0, v1, m);
  }
}
