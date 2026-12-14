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

#include <utility>

EVE_NAMESPACE::_
{
  template<eve::relative_conditional_expr C, typename T, callable_options O>
  std::pair<int, int>
  compress_store_swizzle_mask_num_(EVE_REQUIRES(cpu_), O const&, C c, logical<wide<T, 4>> mask)
  {
    using w_t = wide<T, 4>;
    using l_t = logical<wide<T>>;

    // can only be for 64 bit numbers on 128 bit register
    if constexpr (aggregated_abi<w_t>)
    {
      return compress_store_swizzle_mask_num(c, convert(mask, as<logical<std::uint32_t>>{}));
    }
    else
    {
      static_assert(top_bits<l_t>::bits_per_element == 1);
      int mmask = top_bits{mask, c}.as_int();
      return {(mmask & 7), std::popcount(static_cast<std::uint32_t>(mmask))};
    }
  }

  template<typename T, callable_options O>
  std::pair<int, int>
  compress_store_swizzle_mask_num_(EVE_REQUIRES(cpu_), O const&, logical<wide<T, 8>> mask)
  {
    int su = 0;
    su += mask.get(0);
    su += mask.get(1);
    su += 3 * mask.get(2);
    su += 3 * mask.get(3);
    su += 9 * mask.get(4);
    su += 9 * mask.get(5);
    return std::pair{su, eve::count_true(mask)};
  }

  template<typename T, callable_options O>
  auto compress_store_swizzle_mask_num_(EVE_REQUIRES(cpu_), O const&, logical<wide<T, 16>> mask)
  {
    auto [l, h] = mask.slice();
    auto [l_num, l_count] = compress_store_swizzle_mask_num(l);
    auto [h_num, h_count] = compress_store_swizzle_mask_num(h);

    struct res {
      int l_num;
      int l_count;
      int h_num;
      int h_count;
    };

    return res{l_num, l_count, h_num, h_count};
  }
}
