//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/regular/bit_cast.hpp>
#include <eve/module/core/regular/convert.hpp>
#include <eve/module/core/regular/count_true.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, typename T, typename U, width_type N>
  auto compress_using_native_(EVE_REQUIRES(sve_),
                              O const& opts,
                              wide<T, N> v,
                              logical<wide<U, N>> mask) noexcept
  {
    [[maybe_unused]] auto c = opts[condition_key];

    if constexpr( sizeof(T) < 4 )
    {
      auto u32s     = convert(bit_cast(v, as<as_uinteger_t<wide<T, N>>> {}), as<std::uint32_t> {});
      auto u32_mask = compress_native_mask_convert_and_apply_ignore(c, mask, as<std::uint32_t> {});
      return compress_change_elements(compress_using_native[opts.drop(condition_key)](u32s, u32_mask), as(v));
    }
    else if constexpr( !std::same_as<T, U> || !match_option<condition_key, O, ignore_none_> )
    {
      auto converted = compress_native_mask_convert_and_apply_ignore(c, mask, as<T> {});
      return compress_using_native[opts.drop(condition_key)](v, converted);
    }
    else if constexpr( aggregated_abi<wide<T, N>> )
    {
      auto [l, h]   = v.slice();
      auto [ml, mh] = mask.slice();
      return kumi::cat(compress_using_native(l, ml), compress_using_native(h, mh));
    }
    else
    {
      wide<T, N>  compressed = svcompact(mask, v);
      kumi::tuple cur {compressed, count_true(mask)};
      return kumi::array {cur};
    }
  }
}
