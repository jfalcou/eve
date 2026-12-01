//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/regular/convert.hpp>

EVE_NAMESPACE::_
{

  template<relative_conditional_expr C, typename T, typename U, width_type N, callable_options O>
  auto compress_using_switch_(EVE_REQUIRES(sse2_),
                                 O const&,
                                 C c,
                                 wide<T, N> v,
                                 logical<wide<U, N>> mask) noexcept
    requires (sizeof(U) == 2)
  {
    // make 1 bit top bits
    return compress_using_switch(c, v, convert(mask, as<logical<std::uint8_t>>{}));
  }
}
