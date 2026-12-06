//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/utility/as.hpp>
#include <eve/concept/memory.hpp>
#include <eve/concept/vectorizable.hpp>
#include <eve/detail/abi.hpp>
#include <eve/detail/category.hpp>
#include <eve/detail/function/to_logical.hpp>
#include <eve/detail/function/simd/common/load.hpp>

EVE_NAMESPACE::_
{
  //================================================================================================
  // Regular loads
  //================================================================================================
  template<typename T, width_type N, simd_compatible_ptr<wide<T, N>> Ptr>
   wide<T, N> load_plain(sse2_, Ptr p, as<wide<T, N>>) noexcept
    requires (dereference_as<T, Ptr>::value && x86_abi<abi_t<T, N>>)
  {
    constexpr auto cat = categorize<wide<T, N>>();
    constexpr bool isfull512 = N*sizeof(T) == x86_512_::bytes;
    constexpr bool isfull256 = N*sizeof(T) == x86_256_::bytes;
    constexpr bool isfull128 = N*sizeof(T) == x86_128_::bytes;
    constexpr bool has_fp16 = _::supports_fp16_vector_ops;

    if constexpr( !std::is_pointer_v<Ptr> )
    {
      if constexpr( isfull512 )
      {
              if constexpr( cat == category::float64x8               ) return _mm512_load_pd(p.get());
        else  if constexpr( cat == category::float32x16              ) return _mm512_load_ps(p.get());
        else  if constexpr( cat == category::float16x32 && has_fp16  ) return _mm512_load_ph(p.get());
        else return _mm512_load_si512((__m512i *)p.get());
      }
      else if constexpr( isfull256 )
      {
              if constexpr( cat == category::float64x4               ) return _mm256_load_pd(p.get());
        else  if constexpr( cat == category::float32x8               ) return _mm256_load_ps(p.get());
        else  if constexpr( cat == category::float16x16 && has_fp16  ) return _mm256_load_ph(p.get());
        else return _mm256_load_si256((__m256i *)p.get());
      }
      else if constexpr( isfull128 )
      {
              if constexpr( cat == category::float64x2               ) return _mm_load_pd(p.get());
        else  if constexpr( cat == category::float32x4               ) return _mm_load_ps(p.get());
        else  if constexpr( cat == category::float16x8 && has_fp16   ) return _mm_load_ph(p.get());
        else  return _mm_load_si128((__m128i *)p.get());
      }
      else
      {
        typename wide<T, N>::storage_type that{};
        std::memcpy(&that, p.get(), N * sizeof(T));
        return that;
      }
    }
    else
    {
      if constexpr( isfull512 )
      {
              if constexpr( cat == category::float64x8               ) return _mm512_loadu_pd(p);
        else  if constexpr( cat == category::float32x16              ) return _mm512_loadu_ps(p);
        else  if constexpr( cat == category::float16x32 && has_fp16  ) return _mm512_loadu_ph(p);
        else return _mm512_loadu_si512((__m512i *)p);
      }
      else if constexpr( isfull256 )
      {
              if constexpr( cat == category::float64x4               ) return _mm256_loadu_pd(p);
        else  if constexpr( cat == category::float32x8               ) return _mm256_loadu_ps(p);
        else  if constexpr( cat == category::float16x16 && has_fp16  ) return _mm256_loadu_ph(p);
        else return _mm256_loadu_si256((__m256i *)p);
      }
      else if constexpr( isfull128 )
      {
              if constexpr( cat == category::float64x2               ) return _mm_loadu_pd(p);
        else  if constexpr( cat == category::float32x4               ) return _mm_loadu_ps(p);
        else  if constexpr( cat == category::float16x8 && has_fp16   ) return _mm_loadu_ph(p);
        else  return _mm_loadu_si128((__m128i *)p);
      }
      else
      {
        typename wide<T, N>::storage_type that{};
        std::memcpy(&that, p, N * sizeof(T));
        return that;
      }
    }
  }

  //================================================================================================
  // Masked loads
  //================================================================================================
  template<typename T, width_type N>
  wide<T, N> load_masked_with_alternative(sse2_,
                                          logical<wide<T, N>> m,
                                          wide<T, N>          alt,
                                          T const*            p,
                                          as<wide<T, N>>) noexcept
    requires (x86_abi<abi_t<T, N>> && current_api >= avx512)
  {
    using r_t               = wide<T, N>;
    constexpr bool has_fp16 = _::supports_fp16_vector_ops;
    constexpr auto c        = categorize<r_t>();

    auto mask = m.storage().value;

         if constexpr ( c == category::float64x8  ) return _mm512_mask_loadu_pd(alt, mask, p);
    else if constexpr ( c == category::float64x4  ) return _mm256_mask_loadu_pd(alt, mask, p);
    else if constexpr ( c == category::float64x2  ) return _mm_mask_loadu_pd(alt, mask, p);
    else if constexpr ( c == category::float32x16 ) return _mm512_mask_loadu_ps(alt, mask, p);
    else if constexpr ( c == category::float32x8  ) return _mm256_mask_loadu_ps(alt, mask, p);
    else if constexpr ( c == category::float32x4  ) return _mm_mask_loadu_ps(alt, mask, p);
    else if constexpr ( c == category::float16x32 )
    {
      if constexpr (has_fp16) return _mm512_castsi512_ph(_mm512_mask_loadu_epi16(_mm512_castph_si512(alt), mask, p));
      else                    return _mm512_mask_loadu_epi16(alt, mask, p);
    }
    else if constexpr ( c == category::float16x16 )
    {
      if constexpr (has_fp16) return _mm256_castsi256_ph(_mm256_mask_loadu_epi16(_mm256_castph_si256(alt), mask, p));
      else                    return _mm256_mask_loadu_epi16(alt, mask, p);
    }
    else if constexpr ( c == category::float16x8 )
    {
      if constexpr (has_fp16) return _mm_castsi128_ph(_mm_mask_loadu_epi16(_mm_castph_si128(alt), mask, p));
      else                    return _mm_mask_loadu_epi16(alt, mask, p);
    }
    else if constexpr ( c == category::uint64x8  ) return _mm512_mask_loadu_epi64(alt, mask, p);
    else if constexpr ( c == category::uint64x4  ) return _mm256_mask_loadu_epi64(alt, mask, p);
    else if constexpr ( c == category::uint64x2  ) return _mm_mask_loadu_epi64(alt, mask, p);
    else if constexpr ( c == category::uint32x16 ) return _mm512_mask_loadu_epi32(alt, mask, p);
    else if constexpr ( c == category::uint32x8  ) return _mm256_mask_loadu_epi32(alt, mask, p);
    else if constexpr ( c == category::uint32x4  ) return _mm_mask_loadu_epi32(alt, mask, p);
    else if constexpr ( c == category::uint16x32 ) return _mm512_mask_loadu_epi16(alt, mask, p);
    else if constexpr ( c == category::uint16x16 ) return _mm256_mask_loadu_epi16(alt, mask, p);
    else if constexpr ( c == category::uint16x8  ) return _mm_mask_loadu_epi16(alt, mask, p);
    else if constexpr ( c == category::uint8x64  ) return _mm512_mask_loadu_epi8(alt, mask, p);
    else if constexpr ( c == category::uint8x32  ) return _mm256_mask_loadu_epi8(alt, mask, p);
    else if constexpr ( c == category::uint8x16  ) return _mm_mask_loadu_epi8(alt, mask, p);
  }

  template<typename T, width_type N>
  wide<T, N> load_masked(sse2_, logical<wide<T, N>> m, T const* p, as<wide<T, N>> tgt) noexcept
    requires (x86_abi<abi_t<T, N>> && (current_api >= avx512 || (current_api >= avx && sizeof(T) >= 4)))
  {
    using r_t        = wide<T, N>;
    constexpr auto c = categorize<r_t>();

    if constexpr ( current_api >= avx512 )
    {
      r_t src;
      return load_masked_with_alternative(current_api, m, src, p, tgt);
    }
    else if constexpr ( current_api == avx && match(c, category::uint_) )
    {
      using f_t = conditional_t<sizeof(T) == 8, double, float>;
      using f_w = wide<f_t, N>;

      auto const f_m = bit_cast(m, as<logical<f_w>> {});
      auto const f_p = (f_t const *)p;

      return bit_cast(load_masked(current_api, f_m, f_p, as<f_w> {}), tgt);
    }
    else
    {
      auto mask = m.bits();

           if constexpr ( c == category::float64x4 ) return _mm256_maskload_pd(p, mask);
      else if constexpr ( c == category::float64x2 ) return _mm_maskload_pd(p, mask);
      else if constexpr ( c == category::float32x8 ) return _mm256_maskload_ps(p, mask);
      else if constexpr ( c == category::float32x4 ) return _mm_maskload_ps(p, mask);
      else if constexpr ( c == category::uint64x4  ) return _mm256_maskload_epi64((long long const *)p, mask);
      else if constexpr ( c == category::uint64x2  ) return _mm_maskload_epi64((long long const *)p, mask);
      else if constexpr ( c == category::uint32x8  ) return _mm256_maskload_epi32((std::int32_t const *)p, mask);
      else if constexpr ( c == category::uint32x4  ) return _mm_maskload_epi32((std::int32_t const *)p, mask);
    }
  }
}
