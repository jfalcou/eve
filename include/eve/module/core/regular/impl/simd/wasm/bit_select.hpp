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
  template<typename T, typename U, width_type N, callable_options O>
  wide<T, N> bit_select_(EVE_REQUIRES(simd128_),
                         O const&,
                         wide<U, N> const& m,
                         wide<T, N> const& v0,
                         wide<T, N> const& v1) noexcept
    requires (wasm_abi<abi_t<T, N>> && sizeof(T) == sizeof(U))
  {
    return wasm_v128_bitselect(v0, v1, m);
  }
}
