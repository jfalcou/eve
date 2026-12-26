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
  template<relative_conditional_expr C, typename T, typename U, width_type N>
  logical<wide<T, N>> compress_native_mask_convert_and_apply_ignore(C c,
                                                                    logical<wide<U, N>> mask,
                                                                    as<T>) noexcept
  {
    if constexpr( std::same_as<C, ignore_none_> )
    {
      return convert(mask, as<logical<T>> {});
    }
    else if constexpr( aggregated_abi<wide<U, N>> )
    {
      auto converted = convert(mask, as<logical<T>> {});
      return converted && c.mask(as(converted));
    }
    else
    {
      return convert(mask && c.mask(as(mask)), as<logical<T>> {});
    }
  }

  template<callable_options O, typename T, typename U, width_type N>
  auto compress_using_native_(EVE_REQUIRES(cpu_),
                              O const& opts,
                              wide<T, N> v,
                              logical<wide<U, N>> mask) noexcept
  {
    if constexpr( !std::same_as<T, U> || !match_option<condition_key, O, ignore_none_> )
    {
      auto c = opts[condition_key];
      auto converted = compress_native_mask_convert_and_apply_ignore(c, mask, as<T> {});
      return compress_using_native[opts.drop(condition_key)](v, converted);
    }
    else
    {
      auto [l, h]   = v.slice();
      auto [ml, mh] = mask.slice();
      return kumi::cat(compress_using_native(l, ml), compress_using_native(h, mh));
    }
  }
}
