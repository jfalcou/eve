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
template<arithmetic_scalar_value T, width_type N, callable_options O>
 wide<T, N> min_(EVE_REQUIRES(vmx_),
                                O          const &opts,
                                wide<T, N> const &v0,
                                wide<T, N> const &v1) noexcept requires ppc_abi<abi_t<T, N>>
{
  if constexpr( O::contains(numeric) || O::contains(pedantic)
                || (std::integral<T> && sizeof(T) == 8 && !(current_api >= vsx_2_07)) )
    return min.behavior(cpu_ {}, opts, v0, v1);
  else
    return vec_min(v0.storage(), v1.storage());
}
}
