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

#include <eve/module/core/regular/count_true.hpp>
#include <eve/module/core/regular/if_else.hpp>
#include <eve/module/core/regular/slide_left.hpp>
#include <eve/module/core/regular/zip.hpp>

#include <algorithm>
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

  template <typename T, width_type N>
  auto compress_using_masks_shuffle_(EVE_SUPPORTS(cpu_), wide<T, N> v, std::ptrdiff_t num) noexcept
  {
    using u_t   = eve::as_integer_t<T, unsigned>;
    using bytes = typename wide<T, N>::template rebind<std::uint8_t, sizeof(T) * N>;

    if constexpr ( N == 4 )
    {
      u_t const* pattern_p = pattern_4_elements_bytes_v<u_t>[num].data();
      auto     * bytes_p   = (std::uint8_t const*) (pattern_p);
      auto       bytes_ap  = eve::as_aligned(bytes_p, lanes_t<bytes::size()>{});
      bytes pattern{bytes_ap};

      bytes bytes_v = bit_cast(v, eve::as<bytes>{});
      bytes_v       = byte_16_runtime_shuffle(bytes_v, pattern);
      v             = bit_cast(bytes_v, as(v));

      return v;
    }
    else if constexpr ( N == 8 )
    {
      u_t const* pattern_p = pattern_8_elements_bytes_v<u_t>[num].data();
      auto     * bytes_p   = (std::uint8_t const*) (pattern_p);
      auto       bytes_ap  = eve::as_aligned(bytes_p, lanes_t<bytes::size()>{});
      bytes pattern{bytes_ap};

      // Shuffle
      bytes bytes_v = bit_cast(v, eve::as<bytes>{});
      bytes_v       = byte_16_runtime_shuffle(bytes_v, pattern);
      v             = bit_cast(bytes_v, as(v));

      return v;
    }
  }

  template <typename T, width_type N>
  auto compress_using_masks_to_left_(EVE_SUPPORTS(cpu_), wide<T, N> v)
  {
    if constexpr ( aggregated_abi<wide<T, N>> )
    {
      auto [l, h] = v.slice();
      return wide<T, N>{compress_using_masks_to_left(l), compress_using_masks_to_left(h)};
    }
    else return eve::slide_left(v, eve::index<1>);
  }

  template <typename T>
  constexpr width_type compress_using_masks_max_len()
  {
    constexpr width_type register_bytes = current_api >= avx2 ? 32 : 16;
    return std::min<width_type>(8, register_bytes / sizeof(T));
  }

  template <typename T, width_type N, std::size_t Chunks>
  auto compress_using_masks_shuffle_all(wide<T, N> v, compress_swizzle_mask_res<Chunks> nums) noexcept
  {
    if constexpr ( Chunks == 1 )
    {
      auto [num, count] = get<0>(nums);
      kumi::tuple cur{ compress_using_masks_shuffle(v, num), count };
      return kumi::array{ cur };
    }
    else
    {
      using half = compress_swizzle_mask_res<Chunks / 2>;
      auto [l, h]   = v.slice();
      auto [nl, nh] = kumi::split(nums, kumi::index<Chunks / 2>);
      return kumi::cat(compress_using_masks_shuffle_all(l, half{nl}),
                       compress_using_masks_shuffle_all(h, half{nh}));
    }
  }

  template<relative_conditional_expr C, typename T, typename U, width_type N>
  auto compress_using_masks_2_elements(C c, wide<T, N> v, logical<wide<U, N>> mask) noexcept
  {
    if constexpr ( !C::is_complete )
    {
      return compress_using_masks_2_elements(ignore_none, v, mask && c.mask(as(mask)));
    }
    else if constexpr ( N == 2 )
    {
      auto to_left    = eve::slide_left(v, eve::index<1>);
      auto compressed = eve::if_else(mask, v, to_left);

      kumi::tuple cur{ compressed, eve::count_true(mask) };
      return kumi::array{ cur };
    }
    else if constexpr ( sizeof(U) != sizeof(T) )
    {
      return compress_using_masks_2_elements(c, v, convert(mask, as<logical<T>>{}));
    }
    else
    {
      auto [l, h]   = v.slice();
      auto [ml, mh] = mask.slice();
      return kumi::cat(compress_using_masks_2_elements(c, l, ml),
                       compress_using_masks_2_elements(c, h, mh));
    }
  }

  template<relative_conditional_expr C, typename T, typename U, width_type N>
  auto compress_using_masks_(EVE_SUPPORTS(cpu_),
                             C c,
                             wide<T, N> v,
                             logical<wide<U, N>> mask) noexcept
  {
    static_assert(!C::is_complete || C::is_inverted, "compress_using_masks: ignore_all has to be handled by the caller");

    constexpr width_type len = std::min(N, compress_using_masks_max_len<T>());

    if constexpr ( len == 2 ) return compress_using_masks_2_elements(c, v, mask);
    else if constexpr ( aggregated_abi<wide<U, N>> )
    {
      return compress_using_masks(c, v, convert(mask, as<logical<T>>{}));
    }
    else if constexpr ( len == 4 )
    {
      return compress_using_masks_shuffle_all(v, compress_swizzle_mask_num[c](mask, lanes<4>));
    }
    else
    {
      if constexpr ( !C::is_complete ) mask = mask && c.mask(as(mask));

      // Reduce variations: in each pair from 4 to 3. 10 and 01 become the same.
      // Two last elements don't matter.
      v = eve::if_else(mask, v, compress_using_masks_to_left(v));

      return compress_using_masks_shuffle_all(v, compress_swizzle_mask_num(mask, lanes<8>));
    }
  }
}
