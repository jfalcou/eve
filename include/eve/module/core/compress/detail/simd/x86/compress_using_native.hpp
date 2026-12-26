//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/regular/bit_cast.hpp>
#include <eve/module/core/regular/convert.hpp>
#include <eve/module/core/regular/count_true.hpp>
#include <eve/module/core/regular/logical_and.hpp>

#include <eve/types/top_bits.hpp>

EVE_NAMESPACE::_
{
  template<typename T, typename U, width_type N>
  wide<T, N> do_compress_avx512(wide<T, N> v, top_bits<logical<wide<U, N>>> mask) noexcept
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
    else if constexpr ( match(c, category::float16) )
    {
      auto bits = bit_cast(v, as<wide<std::uint16_t, N>>{});
      return bit_cast(do_compress_avx512(bits, mask), as(v));
    }
    else
    {
      auto widened    = eve::convert(v, eve::as<std::uint32_t>{});
      auto compressed = do_compress_avx512(widened, mask);
      return eve::convert(compressed, eve::as<T>{});
    }
  }

  template<typename T, width_type N> constexpr bool compress_avx512_should_split()
  {
    if ( x86_use_zmm ) return sizeof(T) == 8 ? N > 8 : N > 16;

    if ( sizeof(T) == 8 ) return N > 4;
    if ( sizeof(T) == 4 ) return N > 8;
    if ( sizeof(T) == 2 ) return N > 8;
    return N > 16;
  }

  template<callable_options O, typename T, typename U, width_type N>
  auto compress_using_native_(EVE_REQUIRES(avx512_),
                              O const& opts,
                              wide<T, N> v,
                              logical<wide<U, N>> mask) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;
    static_assert(!C::is_complete || C::is_inverted, "compress_using_native: ignore_all has to be handled by the caller");

    auto c = opts[condition_key];

    if constexpr( aggregated_abi<wide<U, N>> )
    {
      return compress_using_native[c](v, convert(mask, as<logical<T>> {}));
    }
    else if constexpr( compress_avx512_should_split<T, N>() )
    {
      if constexpr( !C::is_complete ) mask = mask && c.mask(as(mask));

      auto [l, h]   = v.slice();
      auto [ml, mh] = mask.slice();
      return kumi::cat(compress_using_native(l, ml), compress_using_native(h, mh));
    }
    else
    {
      top_bits    bits {mask, c};
      kumi::tuple cur {do_compress_avx512(v, bits), count_true(bits)};
      return kumi::array {cur};
    }
  }
}
