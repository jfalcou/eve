//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/implementation.hpp>

EVE_NAMESPACE::_
{
  template<unsigned_scalar_value T, width_type N, callable_options O>
  wide<T, N> popcount_(EVE_REQUIRES(vmx_), O const& o, wide<T, N> v) noexcept
    requires ppc_abi<abi_t<T, N>>
  {
    if constexpr( current_api >= vsx_2_07 ) return vec_popcnt(v.storage());
    else                                    return popcount.behavior(cpu_ {}, o, v);
  }
}
