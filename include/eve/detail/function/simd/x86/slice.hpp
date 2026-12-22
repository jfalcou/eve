//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/category.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/concept/options.hpp>

EVE_NAMESPACE::_
{
  //================================================================================================
  // Single slice
  //================================================================================================
  template<callable_options O, typename T, width_type N, typename Slice>
   wide<T, N / 2>
  slice_(EVE_REQUIRES(sse2_), O const&, wide<T,N> a, Slice) noexcept
      requires x86_abi<abi_t<T, N>>
  {
    constexpr auto s = Slice::value;

    if constexpr( std::same_as<abi_t<T, N>,x86_128_> )
    {
      if constexpr( !s )
      {
        return a.storage();
      }
      else
      {
              if constexpr( std::same_as<T, double> ) return _mm_shuffle_pd(a, a, 0x01);
        else  if constexpr( std::same_as<T, float> )
        {
          if constexpr( N == 4 ) return _mm_shuffle_ps(a, a, 0x0E);
          if constexpr( N == 2 ) return _mm_shuffle_ps(a, a, 0x11);
        }
#if defined(SPY_SUPPORTS_FP16_VECTOR_OPS)
        else  if constexpr( std::same_as<T, eve::float16_t> && _::supports_fp16_vector_ops )
        {
          auto bits = _mm_castph_ps(a);
          if      constexpr( N == 8 ) return _mm_castps_ph(_mm_movehl_ps(bits, bits));
          else if constexpr( N == 4 ) return _mm_castps_ph(_mm_shuffle_ps(bits, bits, 0x01));
          else                        return wide<T, N / 2>{a.get(1)};
        }
#endif
        else
        {
          constexpr auto size = N * sizeof(T);

          if constexpr( N == 2          )  return wide<T, N / 2>{a.get(1)};
          if constexpr( size == abi_t<T, N>::bytes     )  return _mm_shuffle_epi32(a, 0xEE);
          if constexpr( 2 * size == abi_t<T, N>::bytes )  return _mm_shuffle_epi32(a, 0x01);
          else                                    return _mm_shufflelo_epi16(a, 0x01);
        }
      }
    }
    else if constexpr( std::same_as<abi_t<T, N>,x86_256_> )
    {
            if constexpr( std::same_as<T, double> ) return _mm256_extractf128_pd(a, s);
      else  if constexpr( std::same_as<T, float>  ) return _mm256_extractf128_ps(a, s);
#if defined(SPY_SUPPORTS_FP16_VECTOR_OPS)
      else  if constexpr( std::same_as<T, eve::float16_t> && _::supports_fp16_vector_ops)
      {
        return _mm_castps_ph(_mm256_extractf128_ps(_mm256_castph_ps(a), s));
      }
#endif
      else                                          return _mm256_extractf128_si256(a, s);
    }
    else if constexpr( std::same_as<abi_t<T, N>,x86_512_> )
    {
            if constexpr( std::same_as<T, double> )         return _mm512_extractf64x4_pd(a, s);
      else  if constexpr( std::integral<T> && sizeof(T)==8) return _mm512_extracti64x4_epi64(a, s);
#if defined(SPY_SUPPORTS_FP16_VECTOR_OPS)
      else  if constexpr( std::same_as<T, eve::float16_t> && _::supports_fp16_vector_ops )
      {
        return _mm256_castpd_ph(_mm512_extractf64x4_pd(_mm512_castph_pd(a), s));
      }
#endif
      else  if constexpr( spy::supports::avx512::dq_ )
      {
        if constexpr( std::same_as<T, float> )  return _mm512_extractf32x8_ps(a, s);
        else                                    return _mm512_extracti32x8_epi32(a, s);
      }
      else
      {
        // Slice bits via uint64 then go back
        using retarget_t = typename wide<T, N>::template rebind<std::uint64_t>;
        return bit_cast ( slice( bit_cast(a, as<retarget_t>()),Slice{})
                        , as<wide<T, N / 2>>()
                        );
      }
    }
  }

  template<callable_options O, typename T, width_type N, typename Slice>
   logical<wide<T, N / 2>>
  slice_(EVE_REQUIRES(sse2_), O const&, logical<wide<T,N>> a, Slice) noexcept
      requires x86_abi<abi_t<T, N>> && ( !abi_t<T, N>::is_wide_logical )
  {
    using type  = logical<wide<T, N / 2>>;
    using mask  = typename type::storage_type;
    using value = typename mask::type;

    auto v = a.storage().value;

    if constexpr( !Slice::value ) return mask {static_cast<value>(v)};
    else return mask {static_cast<value>(v >> type::size())};
  }

  //================================================================================================
  // Both slice
  //================================================================================================
  template<callable_options O, typename T, width_type N>
   auto slice_(EVE_REQUIRES(sse2_), O const&, wide<T, N> a) noexcept
      requires x86_abi<abi_t<T, N>>
  {
    std::array<wide<T, N / 2>, 2> that{slice(a, lower_), slice(a, upper_)};
    return that;
  }

  template<callable_options O, typename T, width_type N>
   auto slice_(EVE_REQUIRES(sse2_), O const&, logical<wide<T,N>> a) noexcept
      requires x86_abi<abi_t<T, N>> && (!abi_t<T, N>::is_wide_logical)
  {
    std::array<logical<wide<T, N / 2>>,2> that{slice(a, lower_), slice(a, upper_)};
    return that;
  }
}
