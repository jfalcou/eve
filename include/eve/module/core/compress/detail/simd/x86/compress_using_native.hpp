//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/compress/detail/compress_using_bmi.hpp>
#include <eve/module/core/regular/convert.hpp>
#include <eve/module/core/regular/count_true.hpp>

#include <eve/types/top_bits.hpp>

EVE_NAMESPACE::_
{
  template <typename U, width_type N>
  struct do_compress_avx512
  {
    top_bits<logical<wide<U, N>>> mask;

    template <typename T>
    wide<T, N> operator()(wide<T, N> v) const
    {
      constexpr auto c = categorize<wide<T, N>>();

      auto m = mask.as_int();

           if constexpr ( match(c, category::float32x4                     ) ) return _mm_maskz_compress_ps      (m, v);
      else if constexpr ( match(c, category::float32x8                     ) ) return _mm256_maskz_compress_ps   (m, v);
      else if constexpr ( match(c, category::float32x16                    ) ) return _mm512_maskz_compress_ps   (m, v);
      else if constexpr ( match(c, category::int32x4  , category::uint32x4 ) ) return _mm_maskz_compress_epi32   (m, v);
      else if constexpr ( match(c, category::int32x8  , category::uint32x8 ) ) return _mm256_maskz_compress_epi32(m, v);
      else if constexpr ( match(c, category::int32x16 , category::uint32x16) ) return _mm512_maskz_compress_epi32(m, v);
      else if constexpr ( match(c, category::float64x2                     ) ) return _mm_maskz_compress_pd      (m, v);
      else if constexpr ( match(c, category::float64x4                     ) ) return _mm256_maskz_compress_pd   (m, v);
      else if constexpr ( match(c, category::float64x8                     ) ) return _mm512_maskz_compress_pd   (m, v);
      else if constexpr ( match(c, category::int64x2  , category::uint64x2 ) ) return _mm_maskz_compress_epi64   (m, v);
      else if constexpr ( match(c, category::int64x4  , category::uint64x4 ) ) return _mm256_maskz_compress_epi64(m, v);
      else if constexpr ( match(c, category::int64x8  , category::uint64x8 ) ) return _mm512_maskz_compress_epi64(m, v);
      else if constexpr ( N == 16 && !x86_use_zmm )
      {
        do_compress_bmi_avx2<U, N> avx2_impl { mask };
        return  avx2_impl(v);
      }
      else
      {
        auto widened    = eve::convert(v, eve::as<std::uint32_t>{});
        auto compressed = (*this)(widened);
        return eve::convert(compressed, eve::as<T>{});
      }
    }
  };

  template<typename T, width_type N> constexpr bool compress_avx512_should_split()
  {
    if constexpr ( x86_use_zmm )
    {
      if ( sizeof(T) == 8 ) return N > 8;
      else                  return N > 16;
    }
    else
    {
           if ( sizeof(T) == 8 ) return N > 4;
      else if ( sizeof(T) == 4 ) return N > 8;
      else if ( sizeof(T) == 2 ) return N > 8;
      else                       return N > 16;
    }
  }

  template<typename T, typename U, width_type N>
  auto compress_avx512_impl(wide<T, N> v, top_bits<logical<wide<U, N>>> mask) noexcept
  {
    if constexpr ( compress_avx512_should_split<T, N>() )
    {
      auto [l, h] = v.slice();
      auto [ml, mh] = mask.slice();

      auto lr = compress_avx512_impl(l, ml);
      auto hr = compress_avx512_impl(h, mh);

      return kumi::cat(lr, hr);
    }
    else
    {
      v = do_compress_avx512<U, N>{mask}(v);
      kumi::tuple cur {v, count_true(mask)};
      return kumi::tuple<decltype(cur)>{ cur };
    }
  }

  template<relative_conditional_expr C, typename T, typename U, width_type N>
  auto compress_using_native_(EVE_SUPPORTS(avx512_), C c, wide<T, N> v, logical<wide<U, N>> mask) noexcept
  {
    static_assert(!eve::product_type<T>, "compress_using_native does not support product types");
    return compress_avx512_impl(v, top_bits {mask, c});
  }
}
