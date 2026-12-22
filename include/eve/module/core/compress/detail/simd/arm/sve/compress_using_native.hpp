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
#include <eve/module/core/regular/logical_and.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, typename T, typename U, width_type N>
  auto compress_using_native_(EVE_REQUIRES(sve_),
                              O const& opts,
                              wide<T, N> v,
                              logical<wide<U, N>> mask) noexcept
  {
    if constexpr( sizeof(T) < 4 )
    {
      auto bits      = bit_cast(v, as<as_uinteger_t<wide<T, N>>> {});
      auto to_narrow = [](auto chunk)
      {
        auto [part, count] = chunk;
        auto narrow        = convert(part, as<as_uinteger_t<T>> {});
        return kumi::tuple {bit_cast(narrow, as<as_wide_as_t<T, decltype(part)>> {}), count};
      };
      return kumi::map(to_narrow,
                       compress_using_native[opts](convert(bits, as<std::uint32_t> {}), mask));
    }
    else if constexpr( !std::same_as<T, U> )
    {
      return compress_using_native[opts](v, convert(mask, as<logical<T>> {}));
    }
    else if constexpr( !match_option<condition_key, O, ignore_none_> )
    {
      return compress_using_native(v, mask && opts[condition_key].mask(as(mask)));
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
