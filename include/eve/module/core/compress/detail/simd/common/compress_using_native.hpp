//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/regular/convert.hpp>
#include <eve/module/core/regular/logical_and.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, typename T, typename U, width_type N>
  auto compress_using_native_(EVE_REQUIRES(cpu_),
                              O const& opts,
                              wide<T, N> v,
                              logical<wide<U, N>> mask) noexcept
  {
    if constexpr( !std::same_as<T, U> )
    {
      return compress_using_native[opts](v, convert(mask, as<logical<T>>{}));
    }
    else if constexpr( !match_option<condition_key, O, ignore_none_> )
    {
      return compress_using_native(v, mask && opts[condition_key].mask(as(mask)));
    }
    else
    {
      auto [l, h]   = v.slice();
      auto [ml, mh] = mask.slice();
      return kumi::cat(compress_using_native(l, ml), compress_using_native(h, mh));
    }
  }
}
