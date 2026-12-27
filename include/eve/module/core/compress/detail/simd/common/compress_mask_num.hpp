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
  template<eve::relative_conditional_expr C, typename T>
  compress_swizzle_mask_res<1>
  compress_swizzle_mask_num_(EVE_SUPPORTS(cpu_), C c, logical<wide<T, 4>> mask, lanes_t<4> g)
  {
    using w_t = wide<T, 4>;
    using l_t = logical<wide<T>>;

    // can only be for 64 bit numbers on 128 bit register
    if constexpr (aggregated_abi<w_t>)
    {
      return compress_swizzle_mask_num(c, convert(mask, as<logical<std::uint32_t>>{}), g);
    }
    else
    {
      static_assert(top_bits<l_t>::bits_per_element == 1);
      int mmask = top_bits{mask, c}.as_int();
      return {compress_swizzle_mask_chunk_res{mmask & 7, std::popcount(static_cast<std::uint32_t>(mmask))}};
    }
  }

  template<typename T>
  compress_swizzle_mask_res<1>
  compress_swizzle_mask_num_(EVE_SUPPORTS(cpu_), logical<wide<T, 8>> mask, lanes_t<8>)
  {
    int su = 0;
    su += mask.get(0);
    su += mask.get(1);
    su += 3 * mask.get(2);
    su += 3 * mask.get(3);
    su += 9 * mask.get(4);
    su += 9 * mask.get(5);
    return {compress_swizzle_mask_chunk_res{su, eve::count_true(mask)}};
  }

  template<eve::relative_conditional_expr C, typename T, width_type N>
  compress_swizzle_mask_res<N / 4>
  compress_swizzle_mask_num_(EVE_SUPPORTS(cpu_), C c, logical<wide<T, N>> mask, lanes_t<4> len)
    requires (N > 4)
  {
    if constexpr ( !C::is_complete ) mask = mask && c.mask(as(mask));

    auto [l, h] = mask.slice();
    return kumi::cat(compress_swizzle_mask_num[ignore_none](l, len),
                     compress_swizzle_mask_num[ignore_none](h, len));
  }

  template<typename T, width_type N>
  compress_swizzle_mask_res<N / 8>
  compress_swizzle_mask_num_(EVE_SUPPORTS(cpu_), logical<wide<T, N>> mask, lanes_t<8> len)
    requires (N > 8)
  {
    auto [l, h] = mask.slice();
    return kumi::cat(compress_swizzle_mask_num(l, len), compress_swizzle_mask_num(h, len));
  }
}
