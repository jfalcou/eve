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
#include <eve/detail/overload.hpp>
#include <eve/forward.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, typename T, width_type N, integral_scalar_value S>
  wide<T, N> shl_(EVE_REQUIRES(vmx_), O const& opts, wide<T, N> v, wide<S, N> s) noexcept
  requires ppc_abi<abi_t<T, N>>
  {
    if constexpr( sizeof(T) == 8 && !(current_api >= vsx_2_07) )
      return shl.behavior(cpu_ {}, opts, v, s);
    else return vec_sl(v.storage(), convert(s, as<as_integer_t<T, unsigned>> {}).storage());
  }

  template<callable_options O, typename T, width_type N, integral_scalar_value S>
   wide<T, N> shl_(EVE_REQUIRES(vmx_), O const& opts, wide<T, N> v, S s) noexcept
    requires ppc_abi<abi_t<T, N>>
  {
    return shl.behavior(current_api, opts, v, wide<as_integer_t<T, unsigned>, N>{s});
  }
}
