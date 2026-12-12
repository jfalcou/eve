//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

EVE_NAMESPACE::_
{
  template <width_type N, callable_options O>
  
  wide<std::uint8_t, N> byte_16_runtime_shuffle_(EVE_REQUIRES(vmx_)
                                               , O const&
                                               , wide<std::uint8_t, N> what
                                               , wide<std::uint8_t, N> pattern) noexcept
    requires ( N <= 16 )
  {
    return vec_perm(what.storage(), what.storage(), pattern.storage());
  }
}
