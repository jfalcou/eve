//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

// ssse3 -> avx2 (no bmi) ---------------------------------------------------------
// mask based (@aqrit from StackOverflow's idea)

EVE_NAMESPACE::_
{
  template <std::unsigned_integral T>
  constexpr auto idxs_dwords = [] {
    std::array<T, 8> res = {};

    for (unsigned i = 0; i != 8; i += 1)
    {
      unsigned dword_idx = i * sizeof(T) / 4;

      if constexpr ( sizeof(T) == 8 )
      {
        res[i] = std::uint64_t(dword_idx + 1) << 32 | dword_idx;
      }
      else if constexpr ( sizeof(T) == 4 )
      {
        res[i] = dword_idx;
      }
    }

    return res;
  }();

  template <std::unsigned_integral T>
  constexpr auto pattern_4_elements_dwords_v alignas(sizeof(T) * 4) =
    pattern_4_elements(idxs_dwords<T>);

  template <std::unsigned_integral T>
  constexpr auto pattern_8_elements_dwords_v alignas(sizeof(T) * 8) =
    pattern_8_elements(idxs_dwords<T>);

  template <typename T, width_type N>
   wide<T, N> permvar8(wide<T, N> v, __m256i pattern)
    requires (current_api >= avx2)
  {
         if constexpr ( std::integral<T>       ) return _mm256_permutevar8x32_epi32(v, pattern);
    else if constexpr ( std::same_as<T, float> ) return _mm256_permutevar8x32_ps   (v, pattern);
    else
    {
      __m256 f32s = _mm256_castpd_ps(v);
      f32s = _mm256_permutevar8x32_ps(f32s, pattern);
      return _mm256_castps_pd(f32s);
    }
  }

  template<callable_options O, typename T, width_type N>
  kumi::array<wide<T, N>, 1>
  compress_using_masks_shuffle_(EVE_REQUIRES(avx2_), O const&, wide<T, N> v, kumi::array<int, 1> nums) noexcept
    requires ( std::same_as<abi_t<T, N>, x86_256_> )
  {
    using u_t = eve::as_integer_t<T, unsigned>;

    if constexpr ( N == 4 )
    {
      u_t const* pattern_p = pattern_4_elements_dwords_v<u_t>[get<0>(nums)].data();

      wide<u_t, N> pattern { eve::as_aligned(pattern_p, lanes_t<N>{}) };
      return {permvar8(v, pattern)};
    }
    else if constexpr ( N == 8 )
    {
      u_t const* pattern_p = pattern_8_elements_dwords_v<u_t>[get<0>(nums)].data();

      wide<u_t, N> pattern {eve::as_aligned(pattern_p, lanes_t<N>{})};
      return {permvar8(v, pattern)};
    }
  }

  template<callable_options O, typename T>
  kumi::array<wide<T, 8>, 2>
  compress_using_masks_shuffle_(EVE_REQUIRES(ssse3_), O const&, wide<T, 16> v, kumi::array<int, 2> nums) noexcept
    requires ( sizeof(T) == 1 )
  {
    using u_t      = eve::as_integer_t<T, unsigned>;
    using pattern8 = wide<u_t, 8>;

    auto [lo_idx, hi_idx] = nums;

    pattern8 lo_shuffle{eve::as_aligned(pattern_8_elements_bytes_v<u_t>[lo_idx].data(), eve::lanes<8>)};
    pattern8 hi_shuffle{eve::as_aligned(pattern_8_elements_bytes_v<u_t>[hi_idx].data(), eve::lanes<8>)};

    hi_shuffle |= pattern8{0x08};  // adjust higher idxs +8

    wide<T, 8> l = _mm_shuffle_epi8(v, lo_shuffle);
    wide<T, 8> h = _mm_shuffle_epi8(v, hi_shuffle);

    return {l, h};
  }
}
