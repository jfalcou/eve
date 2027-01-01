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
#include <eve/module/core/regular/convert.hpp>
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
  auto count_true_in_groups_reduce_x86(wide<T, N> v, lanes_t<G>) noexcept
    requires (sizeof(T) * G <= 8)
  {
    constexpr auto c = categorize<wide<T, N>>();

    if constexpr( G == 1 ) return count_true_in_groups_wide_to_array(count_true_in_groups_mask_to_1_bit(v));
    else if constexpr( G == 4 && sizeof(T) == 1 )
    {
      wide<std::uint32_t, N / G> res;
      if constexpr( c == category::uint8x32 )
      {
        res = _mm256_madd_epi16(_mm256_maddubs_epi16(_mm256_set1_epi8(1), v), _mm256_set1_epi16(-1));
      }
      else res = _mm_madd_epi16(_mm_maddubs_epi16(_mm_set1_epi8(1), v), _mm_set1_epi16(-1));
      return count_true_in_groups_wide_to_array(res);
    }
    else
    {
      static_assert(sizeof(T) * G == 8);
      wide<std::uint64_t, N / G> res;
      if constexpr( std::same_as<abi_t<T, N>, x86_256_> ) res = _mm256_sad_epu8(count_true_in_groups_mask_to_1_bit(v), _mm256_setzero_si256());
      else                                                res = _mm_sad_epu8(count_true_in_groups_mask_to_1_bit(v), _mm_setzero_si128());
      return count_true_in_groups_wide_to_array(res);
    }
  }

  // Each true adds 0x4080: 1 => 0x4080, 2 => 0x8100.
  // The top bits of the two lower bytes are the count in binary.
  template<arithmetic_scalar_value T, width_type N>
  auto count_true_in_pairs_x86(logical<wide<T, N>> m) noexcept
  {
    if constexpr( sizeof(T) != 2 ) return count_true_in_groups(convert(m, as<logical<std::uint16_t>> {}), lanes<2>);
    else
    {
      wide<std::int16_t, N> weights {-0x4080};

      std::uint32_t bits;
      if constexpr( N == 16 ) bits = _mm256_movemask_epi8(_mm256_madd_epi16(m.bits(), weights));
      else                    bits = _mm_movemask_epi8(_mm_madd_epi16(m.bits(), weights));

      std::array<std::ptrdiff_t, N / 2> res;
      for( std::ptrdiff_t i = 0; i != N / 2; ++i ) res[i] = (bits >> (i * 4)) & 0xf;
      return kumi::to_array(res);
    }
  }

  template<callable_options O, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(sse2_), O const& opts, logical<wide<T, N>> m, lanes_t<G> g) noexcept
    requires(x86_abi<abi_t<T, N>> && G < N)
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    constexpr bool needs_ssse3 = sizeof(T) == 1 && G == 4;

    if      constexpr( current_api >= avx512              ) return count_true_in_groups[opts](top_bits {m}, g);
    else if constexpr( !C::is_complete || !C::is_inverted ) return count_true_in_groups.behavior(cpu_{}, opts, m, g);
    else if constexpr( needs_ssse3 && current_api < ssse3 ) return count_true_in_groups(top_bits {m}, g);
    else if constexpr( sizeof(T) * G >= 16 || (current_api == avx && std::same_as<abi_t<T, N>, x86_256_>) )
    {
      // benchmarks show that even for 4 elements it's better to split than to go to top bits.
      auto [l, h] = m.slice();
      return kumi::cat(count_true_in_groups(l, g), count_true_in_groups(h, g));
    }
    else if constexpr( G == 2 ) return count_true_in_pairs_x86(m);
    else                        return count_true_in_groups_reduce_x86(m.bits(), g);
  }
}
