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
#include <eve/module/core/constant/inf.hpp>
#include <eve/module/core/regular/if_else.hpp>
#include <eve/module/core/regular/rsqrt.hpp>

EVE_NAMESPACE::_
{
  template<floating_scalar_value T, width_type N, callable_options O>
   wide<T, N> sqrt_(EVE_REQUIRES(vsx_),
                                   O          const&opts,
                                   wide<T, N> const& v0) noexcept
  requires ppc_abi<abi_t<T, N>>
  {
    if constexpr(O::contains(lower) || O::contains(upper))
    {
      return sqrt.behavior(cpu_{}, opts, v0);
    }
    else
      return vec_sqrt(v0.storage());
  }
}
