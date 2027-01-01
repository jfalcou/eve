//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/compress/detail/compress_mask_num.hpp>
#include <eve/detail/function/byte_16_runtime_shuffle.hpp>

#include <eve/module/core/regular/if_else.hpp>
#include <eve/module/core/regular/shuffle_v2.hpp>
#include <eve/module/core/regular/zip.hpp>

#include <bit>

EVE_NAMESPACE::_
{
// permutation masks ------------------

  template <std::unsigned_integral T>
  constexpr auto pattern_4_elements(std::array<T, 8> idxs)
  {
    using row = std::array<T, 4>;

    return std::array {
      row{ idxs[3],       0,       0,       0 },  // 000
      row{ idxs[0], idxs[3],       0,       0 },  // 001
      row{ idxs[1], idxs[3],       0,       0 },  // 010
      row{ idxs[0], idxs[1], idxs[3],       0 },  // 011
      row{ idxs[2], idxs[3],       0,       0 },  // 100
      row{ idxs[0], idxs[2], idxs[3],       0 },  // 101
      row{ idxs[1], idxs[2], idxs[3],       0 },  // 110
      row{ idxs[0], idxs[1], idxs[2], idxs[3] },  // 111
    };
  }

  // See compress_store_num for explanation
  template <std::unsigned_integral T>
  constexpr auto pattern_8_elements(std::array<T, 8> idxs)
  {
    using row = std::array<T, 8>;

    std::array<row, 27> res = {};

    for (unsigned i = 0; i != 27; ++i)
    {
      unsigned number_of_9s = 0, number_of_3s = 0, number_of_1s = 0;
      unsigned base_3_value = i;

      if (base_3_value >= 9) ++number_of_9s, base_3_value -= 9;
      if (base_3_value >= 9) ++number_of_9s, base_3_value -= 9;
      if (base_3_value >= 3) ++number_of_3s, base_3_value -= 3;
      if (base_3_value >= 3) ++number_of_3s, base_3_value -= 3;
      if (base_3_value >= 1) ++number_of_1s, base_3_value -= 1;
      if (base_3_value >= 1) ++number_of_1s, base_3_value -= 1;

      auto* it = res[i].data();
      if (number_of_1s) *it++ = idxs[0], --number_of_1s;
      if (number_of_1s) *it++ = idxs[1], --number_of_1s;
      if (number_of_3s) *it++ = idxs[2], --number_of_3s;
      if (number_of_3s) *it++ = idxs[3], --number_of_3s;
      if (number_of_9s) *it++ = idxs[4], --number_of_9s;
      if (number_of_9s) *it++ = idxs[5], --number_of_9s;
      *it++ = idxs[6];
      *it++ = idxs[7];
    }

    return res;
  }

  template <std::unsigned_integral T>
  constexpr auto idxs_bytes = [] {
    std::array<T, 8> res = {};

    // ppc is bigendian
    constexpr bool is_le = std::endian::native == std::endian::little;

    for (unsigned i = 0; i != 8; ++i)
    {
      unsigned byte_idx = i * sizeof(T);

      if constexpr ( sizeof(T) == 4 )
      {
        if constexpr ( is_le ) res[i] = (byte_idx + 3) << 24 | (byte_idx + 2) << 16 | (byte_idx + 1) << 8 | byte_idx;
        else                   res[i] = (byte_idx    ) << 24 | (byte_idx + 1) << 16 | (byte_idx + 2) << 8 | (byte_idx + 3);
      }
      else if constexpr ( sizeof(T) == 2 )
      {
        if constexpr ( is_le ) res[i] = (byte_idx + 1) << 8 | (byte_idx    );
        else                   res[i] = (byte_idx    ) << 8 | (byte_idx + 1);
      }
      else if constexpr ( sizeof(T) == 1 )
      {
        res[i] = byte_idx;
      }
    }

    return res;
  }();

  template <std::unsigned_integral T>
  constexpr auto pattern_4_elements_bytes_v alignas(sizeof(T) * 4) =
    pattern_4_elements(idxs_bytes<T>);

  template <std::unsigned_integral T>
  constexpr auto pattern_8_elements_bytes_v alignas(sizeof(T) * 8) =
    pattern_8_elements(idxs_bytes<T>);

  template<callable_options O, typename T, width_type N, std::size_t M>
  kumi::array<wide<T, N / M>, M>
  compress_using_masks_shuffle_(EVE_REQUIRES(cpu_), O const&, wide<T, N> v, kumi::array<int, M> nums) noexcept
  {
    using u_t   = eve::as_integer_t<T, unsigned>;
    using bytes = typename wide<T, N>::template rebind<std::uint8_t, sizeof(T) * N>;

    if constexpr ( M > 1 )
    {
      auto [l, h]   = v.slice();
      auto [nl, nh] = kumi::split(nums, kumi::index<M / 2>);
      return kumi::cat(compress_using_masks_shuffle(l, nl), compress_using_masks_shuffle(h, nh));
    }
    else if constexpr ( N == 4 )
    {
      u_t const* pattern_p = pattern_4_elements_bytes_v<u_t>[get<0>(nums)].data();
      auto     * bytes_p   = (std::uint8_t const*) (pattern_p);
      auto       bytes_ap  = eve::as_aligned(bytes_p, lanes_t<bytes::size()>{});
      bytes pattern{bytes_ap};

      bytes bytes_v = bit_cast(v, eve::as<bytes>{});
      bytes_v       = byte_16_runtime_shuffle(bytes_v, pattern);
      v             = bit_cast(bytes_v, as(v));

      return {v};
    }
    else if constexpr ( N == 8 )
    {
      u_t const* pattern_p = pattern_8_elements_bytes_v<u_t>[get<0>(nums)].data();
      auto     * bytes_p   = (std::uint8_t const*) (pattern_p);
      auto       bytes_ap  = eve::as_aligned(bytes_p, lanes_t<bytes::size()>{});
      bytes pattern{bytes_ap};

      // Shuffle
      bytes bytes_v = bit_cast(v, eve::as<bytes>{});
      bytes_v       = byte_16_runtime_shuffle(bytes_v, pattern);
      v             = bit_cast(bytes_v, as(v));

      return {v};
    }
  }

  template <typename T, width_type N>
  constexpr std::ptrdiff_t compress_using_masks_group_size()
  {
    constexpr std::size_t shuffle_bytes = current_api >= avx2 ? 32 : 16;
    return N >= 8 && sizeof(T) * 8 <= shuffle_bytes ? 8 : 4;
  }

  inline constexpr auto compress_using_masks_mix_adjacent_pattern = [](int i, int) { return i % 2 == 0 ? i + 1 : we_; };

  template<callable_options O, typename T, typename U, width_type N>
  auto compress_using_masks_(EVE_REQUIRES(cpu_),
                             O const& opts,
                             wide<T, N> v,
                             logical<wide<U, N>> mask) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;
    static_assert(!(C::is_complete && !C::is_inverted), "compress_using_masks: ignore_all has to be handled by the caller");

    constexpr std::ptrdiff_t G = compress_using_masks_group_size<T, N>();

    if constexpr ( aggregated_abi<wide<U, N>> )
    {
      return compress_using_masks[opts](v, convert(mask, as<logical<T>>{}));
    }
    else if constexpr ( G == 8 && !C::is_complete )
    {
      mask = mask && opts[condition_key].mask(as(mask));
      return compress_using_masks(v, mask);
    }
    else
    {
      if constexpr ( G == 8 )
      {
        v = eve::if_else(mask, v, shuffle_v2(v, compress_using_masks_mix_adjacent_pattern));
      }

      auto [nums, counts] = kumi::transpose(compress_mask_num[opts](mask, lanes<G>));
      auto shuffled       = compress_using_masks_shuffle(v, kumi::to_array(nums));
      return kumi::to_array(kumi::zip(shuffled, counts));
    }
  }
}
