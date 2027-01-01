//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/types/top_bits.hpp>

#include <eve/module/core/regular/convert.hpp>
#include <eve/module/core/regular/count_true.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, typename T>
  kumi::array<kumi::tuple<int, int>, 1>
  compress_mask_num_(EVE_REQUIRES(cpu_), O const& opts, logical<wide<T, 4>> mask, lanes_t<4> g) noexcept
  {
    using w_t = wide<T, 4>;
    using l_t = logical<wide<T>>;

    // can only be for 64 bit numbers on 128 bit register
    if constexpr (aggregated_abi<w_t>)
    {
      return compress_mask_num[opts](convert(mask, as<logical<std::uint32_t>>{}), g);
    }
    else
    {
      static_assert(top_bits<l_t>::bits_per_element == 1);
      int mmask = top_bits{mask, opts[condition_key]}.as_int();
      return {kumi::tuple {(mmask & 7), std::popcount(static_cast<std::uint32_t>(mmask))}};
    }
  }

  template<callable_options O, typename T>
  kumi::array<kumi::tuple<int, int>, 1>
  compress_mask_num_(EVE_REQUIRES(cpu_), O const&, logical<wide<T, 8>> mask, lanes_t<8>) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;
    static_assert(C::is_complete && C::is_inverted, "compress_mask_num: ignore is only supported for 4 elements");

    int su = 0;
    su += mask.get(0);
    su += mask.get(1);
    su += 3 * mask.get(2);
    su += 3 * mask.get(3);
    su += 9 * mask.get(4);
    su += 9 * mask.get(5);
    return {kumi::tuple {su, static_cast<int>(eve::count_true(mask))}};
  }

  template<callable_options O, typename T>
  kumi::array<kumi::tuple<int, int>, 2>
  compress_mask_num_(EVE_REQUIRES(cpu_), O const&, logical<wide<T, 16>> mask, lanes_t<8> g) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;
    static_assert(C::is_complete && C::is_inverted, "compress_mask_num: ignore is only supported for 4 elements");

    auto [l, h] = mask.slice();
    return kumi::cat(compress_mask_num(l, g), compress_mask_num(h, g));
  }
}
