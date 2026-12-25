//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/abi.hpp>
#include <eve/detail/function/simd/x86/make.hpp>
#include <eve/detail/implementation.hpp>


EVE_NAMESPACE::_
{
  //================================================================================================
  // 2*128-bits regular combine
  //================================================================================================
  template<typename T, width_type N>
   wide<T, N * 2>
  combine(sse2_ const &, wide<T, N> const &l, wide<T, N> const &h) noexcept
    requires x86_abi<abi_t<T, N>>
  {
    using t_t = wide<T, N * 2>;
    using s_t = typename t_t::storage_type;

         if constexpr ( aggregated_abi<t_t>                 )  return s_t {l , h};
    else if constexpr ( native_simd_for_abi<wide<T, N>, x86_256_> )  // 256 -> 512 on avx512
    {
      if constexpr( std::same_as<T, double> )
      {
        auto il = _mm512_castpd_si512(_mm512_castpd256_pd512(l));
        return _mm512_castsi512_pd(_mm512_inserti64x4(il, _mm256_castpd_si256(h), 1));
      }
      else if constexpr( std::same_as<T, float> )
      {
        auto il = _mm512_castps_si512(_mm512_castps256_ps512(l));
        return _mm512_castsi512_ps(_mm512_inserti32x8(il, _mm256_castps_si256(h), 1));
      }
#if defined(SPY_SUPPORTS_FP16_VECTOR_OPS)
      else if constexpr( std::same_as<T, eve::float16_t> && _::supports_fp16_vector_ops )
      {
        auto il = _mm512_castsi256_si512(_mm256_castph_si256(l));
        return _mm512_castsi512_ph(_mm512_inserti64x4(il, _mm256_castph_si256(h), 1));
      }
#endif
      else
      {
        return _mm512_inserti64x4(_mm512_castsi256_si512(l), h, 1);
      }
    }
    else if constexpr ( native_simd_for_abi<wide<T, N>, x86_128_> )  // 128 -> 256 on avx2
    {
            if constexpr( std::same_as<T, double>) return _mm256_insertf128_pd   (_mm256_castpd128_pd256(l), h, 1);
      else  if constexpr( std::same_as<T, float> ) return _mm256_insertf128_ps   (_mm256_castps128_ps256(l), h, 1);
#if defined(SPY_SUPPORTS_FP16_VECTOR_OPS)
      else  if constexpr( std::same_as<T, eve::float16_t> && _::supports_fp16_vector_ops )
      {
        auto il = _mm256_castsi128_si256(_mm_castph_si128(l));
        return _mm256_castsi256_ph(_mm256_insertf128_si256(il, _mm_castph_si128(h), 1));
      }
#endif
      else                                         return _mm256_insertf128_si256(_mm256_castsi128_si256(l), h, 1);
    }
    else if constexpr( N * sizeof(T) == 8 )
    {
            if constexpr( std::same_as<T, double> ) return _mm_shuffle_pd(l, h, 0);
      else  if constexpr( std::same_as<T, float > ) return _mm_shuffle_ps(l, h, 0x44);
#if defined(SPY_SUPPORTS_FP16_VECTOR_OPS)
      else  if constexpr( std::same_as<T, eve::float16_t> && _::supports_fp16_vector_ops )
      {
        return _mm_castps_ph(_mm_shuffle_ps(_mm_castph_ps(l), _mm_castph_ps(h), 0x44));
      }
#endif
      else                                          return _mm_castps_si128(_mm_shuffle_ps(_mm_castsi128_ps(l),
                                                                            _mm_castsi128_ps(h),
                                                                            0x44));
    }
    else if constexpr( N * sizeof(T) == 4 )
    {
      if constexpr( std::same_as<T, float> )
      {
        t_t that = l.storage();
        that.set(1,h.get(0));
        return that.storage();
      }
#if defined(SPY_SUPPORTS_FP16_VECTOR_OPS)
      else if constexpr( std::same_as<T, eve::float16_t> && _::supports_fp16_vector_ops )
      {
        auto shuffle_ps = _mm_shuffle_ps(_mm_castph_ps(l), _mm_castph_ps(h), 0x44);
        return _mm_castsi128_ph(_mm_shuffle_epi32(_mm_castps_si128(shuffle_ps), 0x88));
      }
#endif
      else
      {
        auto shuffle_ps = _mm_shuffle_ps(_mm_castsi128_ps(l), _mm_castsi128_ps(h), 0x44);
        return _mm_shuffle_epi32(_mm_castps_si128(shuffle_ps), 0x88);
      }
    }
    //==============================================================================================
    // Handle 1/8th and 1/16th -storage - Those cases are obviously integrals
    //==============================================================================================
    else if constexpr( N== 2 )
    {
      return make(eve::as<t_t> {}, l.get(0), l.get(1), h.get(0), h.get(1));
    }
    else if constexpr( N == 1 )
    {
      return make(eve::as<t_t> {}, l.get(0), h.get(0));
    }
  }

  //================================================================================================
  // Non aggregated, skinny logicals
  //================================================================================================
  template<typename T, width_type N>
   logical<wide<T, N * 2>>
  combine ( avx512_ const & , logical<wide<T, N>> const &l
                            , logical<wide<T, N>> const &h
          ) noexcept
      requires x86_abi<abi_t<T, N * 2>>
  {
    using s_t = typename logical<wide<T, N * 2>>::storage_type;
    using i_t  = typename s_t::type;
    return s_t{ static_cast<i_t>((h.bitmap().to_ullong() << h.size()) | l.bitmap().to_ullong())};
  }
}
