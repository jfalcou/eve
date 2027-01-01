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
  template<callable_options O, typename T, width_type N, std::ptrdiff_t G>
  kumi::array<kumi::tuple<int, int>, N / G>
  compress_mask_num_(EVE_REQUIRES(cpu_), O const& opts, logical<wide<T, N>> mask, lanes_t<G> g) noexcept
  {
    using C   = rbr::result::fetch_t<condition_key, O>;
    using w_t = wide<T, N>;
    using l_t = logical<w_t>;

    if constexpr ( aggregated_abi<w_t> && sizeof(T) > 1 )
    {
      // convert to half integers
      // happens to be optimal everywhere where it matters in practice
      using half_t = make_integer_t<sizeof(T) / 2, unsigned>;
      return compress_mask_num[opts](convert(mask, as<logical<half_t>>{}), g);
    }
    // 4 elements can ignore in top_bits
    else if constexpr ( N != 4 && !(C::is_complete && C::is_inverted) )
    {
      return compress_mask_num(mask && opts[condition_key].mask(as(mask)), g);
    }
    else if constexpr ( N > G )
    {
      auto [l, h] = mask.slice();
      return kumi::cat(compress_mask_num(l, g), compress_mask_num(h, g));
    }
    else if constexpr ( top_bits<l_t>::bits_per_element == 1 && G == 4 )
    {
      // we can do better but later diffs.
      int mmask = top_bits{mask, opts[condition_key]}.as_int();
      return {kumi::tuple {(mmask & 7), std::popcount(static_cast<std::uint32_t>(mmask))}};
    }
    else
    {
      // inefficient implementation because it doesn't matter or not supported.
      // maybe we will remove this later, when we port to all platforms like wasm and such.
      static_assert(G == 8 && (current_api >= vmx || current_api >= simd128 || current_api == undefined_simd),
                    "compress_mask_num: calling inefficient implementation");

      int num = 0;
      num += mask.get(0);
      num += mask.get(1);
      num += 3 * mask.get(2);
      num += 3 * mask.get(3);
      num += 9 * mask.get(4);
      num += 9 * mask.get(5);
      return {kumi::tuple {num, static_cast<int>(count_true(mask))}};
    }
  }
}
