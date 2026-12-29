//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/category.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/module/core/regular/shr.hpp>
#include <eve/types/top_bits.hpp>

#include <array>

EVE_NAMESPACE::_
{
  template<unsigned_scalar_value T, width_type N>
  wide<T, N> count_true_in_groups_mask_to_1_bit(wide<T, N> v) noexcept
  {
    if constexpr( sizeof(T) == 1 ) return v & wide<T, N> {1};
    else                           return shr(v, index<sizeof(T) * 8 - 1>);
  }

  template<unsigned_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_add_x86(wide<T, N> v, lanes_t<G>) noexcept
    requires (sizeof(T) * G <= 8)
  {
    constexpr auto c = categorize<wide<T, N>>();

    if constexpr( G == 1 ) return count_true_in_groups_mask_to_1_bit(v);
    else if constexpr( G == 2 && sizeof(T) == 1 )
    {
      wide<std::uint16_t, N / G> res;
      if constexpr( c == category::uint8x32 ) res = _mm256_abs_epi16(_mm256_maddubs_epi16(_mm256_set1_epi8(1), v));
      else                                    res = _mm_abs_epi16(_mm_maddubs_epi16(_mm_set1_epi8(1), v));
      return res;
    }
    else if constexpr( G == 2 && sizeof(T) == 2 )
    {
      wide<std::uint32_t, N / G> res;
      if constexpr( c == category::uint16x16 ) res = _mm256_madd_epi16(v, v);
      else                                    res = _mm_madd_epi16(v, v);
      return res;
    }
    else if constexpr( G == 4 && sizeof(T) == 1 )
    {
      wide<std::uint32_t, N / G> res;
      if constexpr( c == category::uint8x32 )
      {
        res = _mm256_madd_epi16(_mm256_maddubs_epi16(_mm256_set1_epi8(1), v), _mm256_set1_epi16(-1));
      }
      else res = _mm_madd_epi16(_mm_maddubs_epi16(_mm_set1_epi8(1), v), _mm_set1_epi16(-1));
      return res;
    }
    else
    {
      static_assert(sizeof(T) * G == 8);
      wide<std::uint64_t, N / G> res;
      if constexpr( std::same_as<abi_t<T, N>, x86_256_> ) res = _mm256_sad_epu8(count_true_in_groups_mask_to_1_bit(v), _mm256_setzero_si256());
      else                                                res = _mm_sad_epu8(count_true_in_groups_mask_to_1_bit(v), _mm_setzero_si128());
      return res;
    }
  }

  template<callable_options O, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(sse2_), O const& opts, logical<wide<T, N>> m, lanes_t<G> g) noexcept
    requires(x86_abi<abi_t<T, N>> && G < N)
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    constexpr bool needs_ssse3 = sizeof(T) == 1 && (G == 2 || G == 4);

    if      constexpr( current_api >= avx512              ) return count_true_in_groups[opts](top_bits {m}, g);
    else if constexpr( !C::is_complete || !C::is_inverted ) return count_true_in_groups.behavior(cpu_{}, opts, m, g);
    else if constexpr( needs_ssse3 && current_api < ssse3 ) return count_true_in_groups(top_bits {m}, g);
    else if constexpr( sizeof(T) * G > 8 || (current_api == avx && std::same_as<abi_t<T, N>, x86_256_>) )
    {
      // benchmarks show that even for 4 elements it's better to split than to go to top bits.
      auto [l, h] = m.slice();
      return kumi::cat(count_true_in_groups(l, g), count_true_in_groups(h, g));
    }
    else
    {
      auto counts = count_true_in_groups_add_x86(m.bits(), g);

      std::array<std::ptrdiff_t, N / G> res;
      for( std::ptrdiff_t i = 0; i != N / G; ++i ) res[i] = counts.get(i);
      return kumi::to_array(res);
    }
  }
}
