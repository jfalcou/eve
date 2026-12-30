//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/module/core/regular/convert.hpp>
#include <eve/types/top_bits.hpp>

EVE_NAMESPACE::_
{
  template<unsigned_scalar_value T, width_type N>
  std::ptrdiff_t count_true_sad_x86(wide<T, N> m) noexcept
    requires(sizeof(T) * N >= 8)
  {
    __m128i sums = _mm_sad_epu8(wide<T, N> {0} - m, _mm_setzero_si128());
    if constexpr( sizeof(T) * N == 16 ) sums = _mm_add_epi32(sums, _mm_unpackhi_epi64(sums, sums));
    return _mm_cvtsi128_si32(sums);
  }

  template<callable_options O, arithmetic_scalar_value T, width_type N>
  std::ptrdiff_t count_true_(EVE_REQUIRES(sse2_), O const& opts, logical<wide<T, N>> m) noexcept
    requires(current_api < sse4_2 && x86_abi<abi_t<T, N>>)
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    if constexpr( !C::is_complete || !C::is_inverted ) return count_true.behavior(cpu_{}, opts, m);
    else if constexpr( N == 4 && sizeof(T) == 2 ) return count_true(convert(m, as<logical<std::uint8_t>> {}));
    else if constexpr( N <= 4 )
    {
      std::uint64_t bits = top_bits {m}.as_int();

      // The constants are tables indexed by the mask, 4 bits per answer.
      // Shorts have 2 mask bits per element.
      if      constexpr( sizeof(T) == 2 ) return (0x2001'0000'0000'1000 >> (bits * 4)) & 0xf;
      else if constexpr( N <= 2 )         return bits - (bits >> 1);
      else                                return (0x4332'3221'3221'2110 >> (bits * 4)) & 0xf;
    }
    else return count_true_sad_x86(m.bits());
  }
}
