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
  
  wide<std::uint8_t, N> byte_16_runtime_shuffle_(EVE_REQUIRES(ssse3_)
                                               , O const&
                                               , wide<std::uint8_t, N> what
                                               , wide<std::uint8_t, N> pattern) noexcept
    requires ( N <= 16 )
  {
    return _mm_shuffle_epi8(what, pattern);
  }
}
