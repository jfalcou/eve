//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/as.hpp>
#include <eve/concept/value.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/module/core/regular/interleave_shuffle.hpp>
#include <eve/module/core/regular/combine.hpp>
#include <type_traits>
#include <eve/traits/updown.hpp>

EVE_NAMESPACE::_
{
//#######################
// Saturated conversions
//#######################

// 128 bits <-> 128 bits
template<arithmetic_scalar_value In, width_type N, arithmetic_scalar_value Out>
 wide<Out, N> convert_saturated(EVE_REQUIRES(sse2_), wide<In, N> v0, as<Out> tgt) noexcept
{
  if constexpr (std::is_same_v<In, int16_t> && std::is_same_v<Out, int8_t> && (N <= 16))
  {
    if constexpr (N == 16)
    {
      auto [low, high] = v0.slice();
      return _mm_packs_epi16(low, high);
    }
    else if constexpr (N == 8)
    {
      wide<Out, 2 * N> tmp = _mm_packs_epi16(v0, v0);
      auto [low, hi]                    = tmp.slice();
      return low;
    }
    else if constexpr (N <= 8)
    {
      // emulated fallback
      return convert_saturated(EVE_TARGETS(cpu_), v0, tgt);
    }
  }
  else if constexpr (std::is_same_v<In, int32_t> && std::is_same_v<Out, int16_t> && (N <= 8))
  {
    if constexpr (N == 8)
    {
      auto [low, high] = v0.slice();
      return _mm_packs_epi32(low, high);
    }
    else if constexpr (N == 4)
    {
      wide<Out, 2 * N> tmp = _mm_packs_epi32(v0, v0);
      auto [low, hi]       = tmp.slice();
      return low;
    }
    else if constexpr (N <= 4)
    {
      // emulated fallback
      return convert_saturated(EVE_TARGETS(cpu_), v0, tgt);
    }
  }
  else if constexpr (std::is_same_v<In, int16_t> && std::is_same_v<Out, uint8_t> && (N <= 16))
  {
    if constexpr (N == 16)
    {
      auto [low, high] = v0.slice();
      return _mm_packus_epi16(low, high);
    }
    else if constexpr (N == 8)
    {
      wide<Out, 2 * N> tmp = _mm_packus_epi16(v0, v0);
      auto [low, hi]       = tmp.slice();
      return low;
    }
    else if constexpr (N <= 8)
    {
      // emulated fallback
      return convert_saturated(EVE_TARGETS(cpu_), v0, tgt);
    }
  }
  else if constexpr (std::is_same_v<In, int32_t> && std::is_same_v<Out, uint16_t> && (N <= 8) && (current_api >= sse4_1))
  {
    if constexpr (N == 8)
    {
      auto [low, high] = v0.slice();
      return _mm_packus_epi32(low, high);
    }
    else if constexpr (N == 4)
    {
      wide<Out, 2 * N> tmp = _mm_packus_epi32(v0, v0);
      auto [low, hi]       = tmp.slice();
      return low;
    }
    else
    {
      // emulated fallback
      return convert_saturated(EVE_TARGETS(cpu_), v0, tgt);
    }
  }
  else
  {
    // emulated fallback
    return convert_saturated(EVE_TARGETS(cpu_), v0, tgt);
  }
}

//================================================================================================
// 256 bits <-> 256 bits
template<arithmetic_scalar_value In, width_type N, arithmetic_scalar_value Out>
 wide<Out, N> convert_saturated(EVE_REQUIRES(avx2_), wide<In, N> v0, as<Out> tgt) noexcept
{
  if constexpr (std::is_same_v<In, int16_t> && std::is_same_v<Out, int8_t> && (N <= 32))
  {
    if constexpr (N == 32)
    {
      auto [low, high] = v0.slice();
      // vpack works per 128-bit lane, which leaves the quadwords interleaved
      return _mm256_permute4x64_epi64(_mm256_packs_epi16(low, high), 0xD8);
    }
    else if constexpr (N == 16)
    {
      auto [low, high] = v0.slice();
      return _mm_packs_epi16(low, high);
    }
    else if constexpr (N <= 8)
    {
      // emulated fallback
      return convert_saturated(EVE_TARGETS(sse2_), v0, tgt);
    }
  }
  else if constexpr (std::is_same_v<In, int32_t> && std::is_same_v<Out, int16_t> && (N <= 16))
  {
    if constexpr(N == 16)
    {
      auto [low, high] = v0.slice();
      return _mm256_permute4x64_epi64(_mm256_packs_epi32(low, high), 0xD8);
    }
    else if constexpr( N == 8 )
    {
      auto [low, high] = v0.slice();
      return _mm_packs_epi32(low, high);
    }
    else if constexpr (N <= 4)
    {
      // emulated fallback
      return convert_saturated(EVE_TARGETS(sse2_), v0, tgt);
    }
  }
  else if constexpr(std::is_same_v<In, int16_t> && std::is_same_v<Out, uint8_t> && (N <= 32))
  {
    if constexpr (N == 32)
    {
      auto [low, high] = v0.slice();
      return _mm256_permute4x64_epi64(_mm256_packus_epi16(low, high), 0xD8);
    }
    else if constexpr (N == 16)
    {
      auto [low, high] = v0.slice();
      return _mm_packus_epi16(low, high);
    }
    else if constexpr (N <= 16)
    {
      // emulated fallback
      return convert_saturated(EVE_TARGETS(sse2_), v0, tgt);
    }
  }
  else if constexpr (std::is_same_v<In, int32_t> && std::is_same_v<Out, uint16_t> && (N <= 16))
  {
    if constexpr (N == 16)
    {
      auto [low, high] = v0.slice();
      return _mm256_permute4x64_epi64(_mm256_packus_epi32(low, high), 0xD8);
    }
    else if constexpr (N == 8)
    {
      auto [low, high] = v0.slice();
      return _mm_packus_epi32(low, high);
    }
    else if constexpr (N <= 4)
    {
      // emulated fallback
      return convert_saturated(EVE_TARGETS(sse2_), v0, tgt);
    }
  }
  else
  {
    // emulated fallback
    return convert_saturated(EVE_TARGETS(cpu_), v0, tgt);
  }
}

//#######################
//  Normal conversions
//#######################

//================================================================================================
// convert: logical -> logical
//================================================================================================
template<signed_integral_scalar_value T, width_type N, signed_integral_scalar_value U>
 logical<wide<U, N>> convert_impl(EVE_REQUIRES(sse2_), logical<wide<T, N>> v, as<logical<U>> tgt) noexcept
{
  using out_t         = logical<wide<U, N>>;
  constexpr auto c_in = categorize<wide<T, N>>();

  //==============================================================================================
  // For non-wide logical, we only have to convert kmask
  if constexpr( !abi_t<T,N>::is_wide_logical )
  {
    using s_t = typename out_t::storage_type;
    return out_t(s_t {static_cast<typename s_t::type>(v.storage().value)});
  }
  //==============================================================================================
  // Common cases for 32/64->8, 64->16
  // The sizeof(U)/sizeof(T) > 2 case is handled by the generic implementation
  else if constexpr( sizeof(T) / sizeof(U) > 2 )
  {
    return convert(convert(v, as<logical<downgrade_t<as_integer_t<element_type_t<T>, signed>>>> {}), tgt);
  }
  //==============================================================================================
  // Common cases for 8->16, 16->32, 32->64
  else if constexpr( sizeof(U) / sizeof(T) == 2 )
  {
    return bit_cast(interleave_shuffle(v, v), as<out_t> {});
  }
  //==============================================================================================
  // 16 bits cases
  else if constexpr( c_in == category::int16x8  && sizeof(U) == 1 ) return _mm_packs_epi16(v, v);
  else if constexpr( c_in == category::int16x16 && sizeof(U) == 1 ) return _mm_packs_epi16(v.slice(lower_), v.slice(upper_));
  //==============================================================================================
  // 32 bits cases
  else if constexpr( c_in == category::int32x4 && sizeof(U) == 2 ) return _mm_packs_epi32(v, v);
  else if constexpr( c_in == category::int32x8 && sizeof(U) == 2 ) return _mm_packs_epi32(v.slice(lower_), v.slice(upper_));
  //==============================================================================================
  // All other cases go to the generic implementation
  else return convert_impl(EVE_TARGETS(cpu_), v, tgt);
}

//================================================================================================
// convert: float64 -> U
//================================================================================================
template<arithmetic_scalar_value U, width_type N>
 wide<U, N> convert_impl(EVE_REQUIRES(sse2_), wide<double, N> v, as<U> tgt) noexcept
{
  constexpr auto c_i  = categorize<wide<double, N>>();
  constexpr auto c_o  = categorize<wide<U, N>>();
  constexpr auto a512 = current_api >= avx512;

  using t_t           = as<upgrade_t<as_integer_t<element_type_t<U>, signed>>>;

  if constexpr( c_i == category::float64x2 && c_o == category::float32x4        ) return _mm_cvtpd_ps(v);
  else if constexpr( c_i == category::float64x4 && c_o == category::float32x4        ) return _mm256_cvtpd_ps(v);
  else if constexpr( c_i == category::float64x8 && c_o == category::float32x8        ) return _mm512_cvtpd_ps(v);
  else if constexpr( c_i == category::float64x2 && c_o == category::int64x2 && a512  ) return _mm_cvttpd_epi64(v);
  else if constexpr( c_i == category::float64x4 && c_o == category::int64x4 && a512  ) return _mm256_cvttpd_epi64(v);
  else if constexpr( c_i == category::float64x8 && c_o == category::int64x8          ) return _mm512_cvttpd_epi64(v);
  else if constexpr( c_i == category::float64x2 && c_o == category::uint64x2 && a512 ) return _mm_cvttpd_epu64(v);
  else if constexpr( c_i == category::float64x4 && c_o == category::uint64x4 && a512 ) return _mm256_cvttpd_epu64(v);
  else if constexpr( c_i == category::float64x8 && c_o == category::uint64x8         ) return _mm512_cvttpd_epu64(v);
  else if constexpr( c_i == category::float64x2 && c_o == category::int32x4          ) return _mm_cvttpd_epi32(v);
  else if constexpr( c_i == category::float64x4 && c_o == category::int32x4          ) return _mm256_cvttpd_epi32(v);
  else if constexpr( c_i == category::float64x8 && c_o == category::int32x8          ) return _mm512_cvttpd_epi32(v);
  else if constexpr( c_i == category::float64x2 && c_o == category::uint32x4 && a512 ) return _mm_cvttpd_epu32(v);
  else if constexpr( c_i == category::float64x4 && c_o == category::uint32x4 && a512 ) return _mm256_cvttpd_epu32(v);
  else if constexpr( c_i == category::float64x8 && c_o == category::uint32x8         ) return _mm512_cvttpd_epu32(v);
  else if constexpr( std::same_as<U, eve::float16_t> )
  {
    if constexpr (eve::_::supports_fp16_vector_ops)
    {
      if      constexpr (c_i == category::float64x2)                                   return _mm_cvtpd_ph(v);
      else if constexpr (c_i == category::float64x4)                                   return _mm256_cvtpd_ph(v);
      else if constexpr (c_i == category::float64x8)                                   return _mm512_cvtpd_ph(v);
      else                                                                             return convert_impl(EVE_TARGETS(cpu_), v, tgt);
    }
    else                                                                               return convert(convert(v, as<float>{}), tgt);
  }
  else if constexpr( sizeof(U) <= 2                                                  ) return convert(convert(v, t_t {}), tgt);
  else return convert_impl(EVE_TARGETS(cpu_), v, tgt);
}

//================================================================================================
// convert: float32 -> U
//================================================================================================
template<arithmetic_scalar_value U, width_type N>
 wide<U, N> convert_impl(EVE_REQUIRES(sse2_), wide<float, N> v, as<U> tgt) noexcept
{
  constexpr auto c_i  = categorize<wide<float, N>>();
  constexpr auto c_o  = categorize<wide<U, N>>();
  constexpr bool a512 = current_api >= avx512;
  constexpr bool f16c = _::supports_fp16_vector_conversion;

  using i32_t = as<std::int32_t>;

       if constexpr( c_i == category::float32x4  && c_o == category::float64x2        ) return _mm_cvtps_pd(v);
  else if constexpr( c_i == category::float32x4  && c_o == category::float64x4        ) return _mm256_cvtps_pd(v);
  else if constexpr( c_i == category::float32x8  && c_o == category::float64x8        ) return _mm512_cvtps_pd(v);
  else if constexpr( c_i == category::float32x4  && c_o == category::int64x2 && a512  ) return _mm_cvttps_epi64(v);
  else if constexpr( c_i == category::float32x4  && c_o == category::int64x4 && a512  ) return _mm256_cvttps_epi64(v);
  else if constexpr( c_i == category::float32x8  && c_o == category::int64x8 && a512  ) return _mm512_cvttps_epi64(v);
  else if constexpr( c_i == category::float32x4  && c_o == category::uint64x2 && a512 ) return _mm_cvttps_epu64(v);
  else if constexpr( c_i == category::float32x4  && c_o == category::uint64x4 && a512 ) return _mm256_cvttps_epu64(v);
  else if constexpr( c_i == category::float32x8  && c_o == category::uint64x8 && a512 ) return _mm512_cvttps_epu64(v);
  else if constexpr( c_i == category::float32x4  && c_o == category::int32x4          ) return _mm_cvttps_epi32(v);
  else if constexpr( c_i == category::float32x8  && c_o == category::int32x8          ) return _mm256_cvttps_epi32(v);
  else if constexpr( c_i == category::float32x16 && c_o == category::int32x16         ) return _mm512_cvttps_epi32(v);
  else if constexpr( c_i == category::float32x4  && c_o == category::uint32x4 && a512 ) return _mm_cvttps_epu32(v);
  else if constexpr( c_i == category::float32x8  && c_o == category::uint32x8 && a512 ) return _mm256_cvttps_epu32(v);
  else if constexpr( c_i == category::float32x16 && c_o == category::uint32x16        ) return _mm512_cvttps_epu32(v);
  else if constexpr( c_i == category::float32x4  && c_o == category::uint32x4         )
  {
    auto const bias = _mm_set1_ps(0x1p31f);
    auto const big  = _mm_cmpge_ps(v, bias);
    auto const r    = _mm_cvttps_epi32(_mm_sub_ps(v, _mm_and_ps(big, bias)));
    return _mm_xor_si128(r, _mm_slli_epi32(_mm_castps_si128(big), 31));
  }
  else if constexpr( c_i == category::float32x8  && c_o == category::uint32x8         )
  {
    auto const bias = _mm256_set1_ps(0x1p31f);
    auto const big  = _mm256_cmp_ps(v, bias, _CMP_GE_OQ);
    auto const r    = _mm256_cvttps_epi32(_mm256_sub_ps(v, _mm256_and_ps(big, bias)));
    auto const sign = _mm256_and_ps(big, _mm256_set1_ps(-0.f));
    return _mm256_castps_si256(_mm256_xor_ps(_mm256_castsi256_ps(r), sign));
  }
  else if constexpr (std::same_as<U, eve::float16_t>)
  {
    if constexpr (eve::_::supports_fp16_vector_ops)
    {
      if      constexpr( c_i == category::float32x4)                                    return _mm_cvtxps_ph(v);
      else if constexpr( c_i == category::float32x8)                                    return _mm256_cvtxps_ph(v);
      else if constexpr( c_i == category::float32x16)                                   return _mm512_cvtxps_ph(v);
      else                                                                              return convert_impl(EVE_TARGETS(cpu_), v, tgt);
    }
    else
    {
      constexpr auto round = _MM_FROUND_TO_NEAREST_INT;
      if      constexpr( c_i == category::float32x4 && f16c)                            return _mm_cvtps_ph(v, round);
      else if constexpr( c_i == category::float32x8 && f16c)                            return _mm256_cvtps_ph(v, round);
      else if constexpr( c_i == category::float32x16 && a512)                           return _mm512_cvtps_ph(v, round);
      else                                                                              return convert_impl(EVE_TARGETS(cpu_), v, tgt);
    }
  }
  else if constexpr( sizeof(U) <= 2                                                   ) return convert(convert(v, i32_t {}), tgt);
  else                                                                                  return convert_impl(EVE_TARGETS(cpu_), v, tgt);
}

//================================================================================================
// convert: float16 -> U
//================================================================================================
template<arithmetic_scalar_value U, width_type N>
 wide<U, N> convert_impl(EVE_REQUIRES(sse2_), wide<eve::float16_t, N> v, as<U> tgt) noexcept
{
  constexpr auto c_i  = categorize<wide<eve::float16_t, N>>();
  constexpr auto c_o  = categorize<wide<U, N>>();
  constexpr bool f16c = _::supports_fp16_vector_conversion;
  constexpr bool a512 = current_api >= avx512;

  if constexpr (eve::_::supports_fp16_vector_ops)
  {
    if      constexpr (c_i == category::float16x8  && c_o == category::float32x4)       return _mm_cvtxph_ps(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::float32x8)       return _mm256_cvtxph_ps(v);
    else if constexpr (c_i == category::float16x16 && c_o == category::float32x16)      return _mm512_cvtxph_ps(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::float64x2)       return _mm_cvtph_pd(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::float64x4)       return _mm256_cvtph_pd(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::float64x8)       return _mm512_cvtph_pd(v);

    else if constexpr (c_i == category::float16x8  && c_o == category::int16x8)         return _mm_cvttph_epi16(v);
    else if constexpr (c_i == category::float16x16 && c_o == category::int16x16)        return _mm256_cvttph_epi16(v);
    else if constexpr (c_i == category::float16x32 && c_o == category::int16x32)        return _mm512_cvttph_epi16(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::int32x4)         return _mm_cvttph_epi32(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::int32x8)         return _mm256_cvttph_epi32(v);
    else if constexpr (c_i == category::float16x16 && c_o == category::int32x16)        return _mm512_cvttph_epi32(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::int64x2)         return _mm_cvttph_epi64(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::int64x4)         return _mm256_cvttph_epi64(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::int64x8)         return _mm512_cvttph_epi64(v);

    else if constexpr (c_i == category::float16x8  && c_o == category::uint16x8)         return _mm_cvttph_epu16(v);
    else if constexpr (c_i == category::float16x16 && c_o == category::uint16x16)        return _mm256_cvttph_epu16(v);
    else if constexpr (c_i == category::float16x32 && c_o == category::uint16x32)        return _mm512_cvttph_epu16(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::uint32x4)         return _mm_cvttph_epu32(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::uint32x8)         return _mm256_cvttph_epu32(v);
    else if constexpr (c_i == category::float16x16 && c_o == category::uint32x16)        return _mm512_cvttph_epu32(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::uint64x2)         return _mm_cvttph_epu64(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::uint64x4)         return _mm256_cvttph_epu64(v);
    else if constexpr (c_i == category::float16x8  && c_o == category::uint64x8)         return _mm512_cvttph_epu64(v);
    else if constexpr (sizeof(U) == 1)                                                   return convert(convert(v, as<upgrade_t<U>>{}), tgt);
    else if constexpr (aggregated_abi<abi_t<U, N>>)
    {
      const auto [low, high] = v.slice();
      return eve::combine(
        convert_impl(EVE_TARGETS(current_api_type), low, tgt),
        convert_impl(EVE_TARGETS(current_api_type), high, tgt)
      );
    }
    else                                                                                 return convert_impl(EVE_TARGETS(cpu_), v, tgt);
  }
  else if constexpr (c_i == category::float16x8  && c_o == category::float32x4  && f16c) return _mm_cvtph_ps(v);
  else if constexpr (c_i == category::float16x8  && c_o == category::float32x8  && f16c) return _mm256_cvtph_ps(v);
  else if constexpr (c_i == category::float16x16 && c_o == category::float32x16 && a512) return _mm512_cvtph_ps(v);
  else if constexpr (c_i == category::float16x32 && std::same_as<U, float> && a512)
  {
    const auto [low, high] = v.slice();
    return eve::combine(
      convert_impl(EVE_TARGETS(current_api_type), low, tgt),
      convert_impl(EVE_TARGETS(current_api_type), high, tgt)
    );
  }
  else                                                                                   return convert_impl(EVE_TARGETS(cpu_), v, tgt);
}

//================================================================================================
// convert: (u)int64 -> U
//================================================================================================
template<integral_scalar_value T, width_type N, arithmetic_scalar_value U>
 wide<U, N> convert_impl(EVE_REQUIRES(sse2_), wide<T, N> v, as<U> tgt) noexcept
    requires(sizeof(T) == 8)
{
  constexpr auto c_i    = categorize<wide<T, N>>();
  constexpr auto c_o    = categorize<wide<U, N>>();
  constexpr auto a512   = current_api >= avx512;
  constexpr auto aavx2  = current_api >= avx2;
  constexpr auto mi64x4 = match(c_i, category::int64x4, category::uint64x4);
  constexpr auto mi64x8 = match(c_i, category::int64x8, category::uint64x8);
  constexpr auto mo32x4 = match(c_o, category::int32x4, category::uint32x4);

       if constexpr( c_i == category::int64x2  && c_o == category::float64x2 && a512 ) return _mm_cvtepi64_pd(v);
  else if constexpr( c_i == category::uint64x2 && c_o == category::float64x2 && a512 ) return _mm_cvtepu64_pd(v);
  else if constexpr( c_i == category::int64x2  && c_o == category::float32x4 && a512 ) return _mm_cvtepi64_ps(v);
  else if constexpr( c_i == category::uint64x2 && c_o == category::float32x4 && a512 ) return _mm_cvtepu64_ps(v);
  else if constexpr( std::same_as<U, eve::float16_t> )
  {
    if constexpr (_::supports_fp16_vector_ops)
    {
      if      constexpr (c_i == category::int64x2)                                     return _mm_cvtepi64_ph(v);
      else if constexpr (c_i == category::int64x4)                                     return _mm256_cvtepi64_ph(v);
      else if constexpr (c_i == category::int64x8)                                     return _mm512_cvtepi64_ph(v);
      else if constexpr (c_i == category::uint64x2)                                    return _mm_cvtepu64_ph(v);
      else if constexpr (c_i == category::uint64x4)                                    return _mm256_cvtepu64_ph(v);
      else if constexpr (c_i == category::uint64x8)                                    return _mm512_cvtepu64_ph(v);
      else                                                                             return convert_impl(EVE_TARGETS(cpu_), v, tgt);
    }
    else if constexpr (_::supports_fp16_vector_conversion) return convert(convert(v, as<float> {}), tgt);
    else                                                        return convert_impl(EVE_TARGETS(cpu_), v, tgt);
  }
  // ===============================================================================================================
  else if constexpr( N <= 2 && c_o == category::int16x8  && a512 ) return _mm_cvtepi64_epi16(v);
  else if constexpr( N <= 2 && c_o == category::uint16x8 && a512 ) return _mm_cvtepi64_epi16(v);
  else if constexpr( N <= 2 && c_o == category::int8x16  && a512 ) return _mm_cvtepi64_epi8(v);
  else if constexpr( N <= 2 && c_o == category::uint8x16 && a512 ) return _mm_cvtepi64_epi8(v);
  else if constexpr( N <= 2 && mo32x4 && a512                    ) return _mm_cvtepi64_epi32(v);
  else if constexpr( N <= 2 && mo32x4                            ) return convert_integers_shuffle(v, tgt);
  else if constexpr( N <= 2 && (match(c_o, category::integer_))  ) return convert(convert(v, as<upgrade_t<U>> {}), tgt);
  else if constexpr( N <= 2                                      ) return convert_impl(EVE_TARGETS(cpu_), v, tgt);
  // ===============================================================================================================
  else if constexpr( c_i == category::int64x4  && c_o == category::float64x4 && a512 ) return _mm256_cvtepi64_pd(v);
  else if constexpr( c_i == category::uint64x4 && c_o == category::float64x4 && a512 ) return _mm256_cvtepu64_pd(v);
  else if constexpr( c_i == category::int64x4  && c_o == category::float32x4 && a512 ) return _mm256_cvtepi64_ps(v);
  else if constexpr( c_i == category::uint64x4 && c_o == category::float32x4 && a512 ) return _mm256_cvtepu64_ps(v);
  // ===============================================================================================================
  else if constexpr( mi64x4 && c_o == category::int32x4  && a512 ) return _mm256_cvtepi64_epi32(v);
  else if constexpr( mi64x4 && c_o == category::uint32x4 && a512 ) return _mm256_cvtepi64_epi32(v);
  else if constexpr( mi64x4 && c_o == category::int16x8  && a512 ) return _mm256_cvtepi64_epi16(v);
  else if constexpr( mi64x4 && c_o == category::uint16x8 && a512 ) return _mm256_cvtepi64_epi16(v);
  else if constexpr( mi64x4 && c_o == category::int8x16  && a512 ) return _mm256_cvtepi64_epi8(v);
  else if constexpr( mi64x4 && c_o == category::uint8x16 && a512 ) return _mm256_cvtepi64_epi8(v);
  else if constexpr( mi64x4 && sizeof(U) <= 2                    ) return convert(convert(v, as<upgrade_t<U>> {}), tgt);
  else if constexpr( mi64x4 && mo32x4 && aavx2 )
  {
    auto const p = _mm256_permutevar8x32_epi32(v, _mm256_set_epi32(7, 5, 3, 1, 6, 4, 2, 0));
#ifdef __clang__
    // clang understands better the semantic of permutevar8x32 + extractf128
    // than permutevar8x32 + castsi256_si128. We can see this by
    // looking at the LLVM IR generated by these sequences: https://godbolt.org/z/K4dnTWPWo
    // With extractf128, we can see that clang understands that we are
    // truncating a vector of <4 x i64> to a vector of <4 x i32>. With
    // castsi256_si128, it generates a bunch of shuffles (which are still
    // semantically equivalent). Nevertheless, with only this code, we see
    // that the codegen in the end is the same.
    //
    // But interesting optimizations can then occur on more complex code,
    // like this one: https://godbolt.org/z/45sor8Ta1. In this case, we are
    // truncating and then zero-extending our vector, which can be optimized
    // as a simple mask operation (only keeping the low 32 bits of each
    // 64-bit packed number). By looking at the generated LLVM IR, we can see
    // that LLVM successfully manages to understand & optimize this if we use
    // extractf128, whereas it is not the case with castsi256_si128! The
    // codegen also looks far better, and only use 1-latency cycle
    // instructions.
    return _mm256_extractf128_si256(p, 0);
#else
    return _mm256_castsi256_si128(p);
#endif
  }
  else if constexpr ( mi64x4 && mo32x4                                        ) return convert_slice(v, tgt);
  else if constexpr ( mi64x4                                                  ) return convert_impl(EVE_TARGETS(cpu_), v, tgt);
  else if constexpr ( c_i == category::int64x8  && c_o == category::float64x8 ) return _mm512_cvtepi64_pd(v);
  else if constexpr ( c_i == category::uint64x8 && c_o == category::float64x8 ) return _mm512_cvtepu64_pd(v);
  else if constexpr ( c_i == category::int64x8  && c_o == category::float32x8 ) return _mm512_cvtepi64_ps(v);
  else if constexpr ( c_i == category::uint64x8 && c_o == category::float32x8 ) return _mm512_cvtepu64_ps(v);
  else if constexpr ( mi64x8 && sizeof(U) == 4                                ) return _mm512_cvtepi64_epi32(v);
  else if constexpr ( mi64x8 && sizeof(U) == 2                                ) return _mm512_cvtepi64_epi16(v);
  else if constexpr ( mi64x8 && sizeof(U) == 1                                ) return _mm512_cvtepi64_epi8(v);
  else if constexpr ( (sizeof(U) == 1) && (N >= 4)                     ) return convert(convert(v, as<upgrade_t<U>> {}), tgt);
  else return convert_impl(EVE_TARGETS(cpu_), v, tgt);
}

//================================================================================================
// convert: (u)int32 -> U
//================================================================================================
template<integral_scalar_value T, width_type N, arithmetic_scalar_value U>
 wide<U, N> convert_impl(EVE_REQUIRES(sse2_), wide<T, N> v, as<U> tgt) noexcept
    requires(sizeof(T) == 4)
{
  constexpr auto c_i   = categorize<wide<T, N>>();
  constexpr auto c_o   = categorize<wide<U, N>>();
  constexpr bool a512  = current_api >= avx512;
  constexpr bool aavx2 = current_api >= avx2;
  constexpr bool asse4 = current_api >= sse4_1;

  //==============================================================================================
  // (u)int32 -> float(32/64)
  //==============================================================================================
       if constexpr( c_i == category::int32x4   && c_o == category::float64x2         ) return _mm_cvtepi32_pd(v);
  else if constexpr( c_i == category::int32x4   && c_o == category::float64x4         ) return _mm256_cvtepi32_pd(v);
  else if constexpr( c_i == category::int32x8   && c_o == category::float64x8         ) return _mm512_cvtepi32_pd(v);
  else if constexpr( c_i == category::uint32x4  && c_o == category::float64x2 && a512 ) return _mm_cvtepu32_pd(v);
  else if constexpr( c_i == category::uint32x4  && c_o == category::float64x4 && a512 ) return _mm256_cvtepu32_pd(v);
  else if constexpr( c_i == category::uint32x4  && c_o == category::float64x4         ) return convert_slice(v, tgt);
  else if constexpr( c_i == category::uint32x8  && c_o == category::float64x8         ) return _mm512_cvtepu32_pd(v);
  else if constexpr( c_i == category::int32x4   && c_o == category::float32x4         ) return _mm_cvtepi32_ps(v);
  else if constexpr( c_i == category::uint32x4  && c_o == category::float32x4 && a512 ) return _mm_cvtepu32_ps(v);
  else if constexpr( c_i == category::int32x8   && c_o == category::float32x8         ) return _mm256_cvtepi32_ps(v);
  else if constexpr( c_i == category::uint32x8  && c_o == category::float32x8 && a512 ) return _mm256_cvtepu32_ps(v);
  else if constexpr( c_i == category::uint32x8  && c_o == category::float32x8         ) return convert_slice(v, tgt);
  else if constexpr( c_i == category::int32x16  && c_o == category::float32x16        ) return _mm512_cvtepi32_ps(v);
  else if constexpr( c_i == category::uint32x16 && c_o == category::float32x16        ) return _mm512_cvtepu32_ps(v);
  else if constexpr (std::same_as<U, eve::float16_t>)
  {
    if constexpr (_::supports_fp16_vector_ops)
    {
      if      constexpr (c_i == category::int32x4)                                      return _mm_cvtepi32_ph(v);
      else if constexpr (c_i == category::int32x8)                                      return _mm256_cvtepi32_ph(v);
      else if constexpr (c_i == category::int32x16)                                     return _mm512_cvtepi32_ph(v);
      else if constexpr (c_i == category::uint32x4)                                     return _mm_cvtepu32_ph(v);
      else if constexpr (c_i == category::uint32x8)                                     return _mm256_cvtepu32_ph(v);
      else if constexpr (c_i == category::uint32x16)                                    return _mm512_cvtepu32_ph(v);
      else                                                                              return convert_impl(EVE_TARGETS(cpu_), v, tgt);
    }
    else if constexpr (_::supports_fp16_vector_conversion) return convert(convert(v, as<float>{}), tgt);
    else                                                        return convert_impl(EVE_TARGETS(cpu_), v, tgt);
  }
  else if constexpr( c_i == category::uint32x4  && c_o == category::float32x4 )
  {
    // Both 16-bit halves are exact in float, so the sum rounds once
    auto hi = convert(bit_cast(v >> 16, as<wide<std::int32_t, N>> {}), tgt);
    auto lo = convert(bit_cast(v & 0xFFFFu, as<wide<std::int32_t, N>> {}), tgt);
    return hi * 65536.f + lo;
  }
  else if constexpr( c_i == category::uint32x4  && match(c_o, category::float_) )
  {
    // From https://stackoverflow.com/a/40766669/737268
    auto y = convert(bit_cast(v >> 1, as<wide<std::int32_t, N>> {}), tgt);
    auto x = convert(bit_cast(v, as<wide<std::int32_t, N>> {}) & 1, tgt);
    return x + y + y;
  }
  //==============================================================================================
  // (u)int32 -> (u)int*
  //==============================================================================================
  else if constexpr ( c_i == category::int32x4  && match(c_o, category::int64x4, category::uint64x4) && aavx2 ) return _mm256_cvtepi32_epi64(v);
  else if constexpr ( c_i == category::uint32x4 && match(c_o, category::int64x4, category::uint64x4) && aavx2 ) return _mm256_cvtepu32_epi64(v);
  else if constexpr ( c_i == category::int32x4  && match(c_o, category::int64x2, category::uint64x2) && asse4 ) return _mm_cvtepi32_epi64(v);
  else if constexpr ( c_i == category::uint32x4 && match(c_o, category::int64x2, category::uint64x2) && asse4 ) return _mm_cvtepu32_epi64(v);
  else if constexpr ( c_i == category::int32x8  && match(c_o, category::int64x8, category::uint64x8) && a512  ) return _mm512_cvtepi32_epi64(v);
  else if constexpr ( c_i == category::uint32x8 && match(c_o, category::int64x8, category::uint64x8) && a512  ) return _mm512_cvtepu32_epi64(v);
  else if constexpr ( N <= 2  && std::is_signed_v<T>   && sizeof(U) == 8) return _mm_unpacklo_epi32(v, _mm_srai_epi32(v,31));
  else if constexpr ( N <= 2  && std::is_unsigned_v<T> && sizeof(U) == 8) return _mm_unpacklo_epi32(v, zero(as(v)));
  else if constexpr ( N <= 4  && sizeof(U) == 2 && a512 ) return _mm_cvtepi32_epi16(v);
  else if constexpr ( N <= 2  && sizeof(U) == 2         ) return _mm_shufflelo_epi16(v, 8);
  else if constexpr ( N == 8  && sizeof(U) == 2 && a512 ) return _mm256_cvtepi32_epi16(v);
  else if constexpr ( N <= 4  && sizeof(U) == 1 && a512 ) return _mm_cvtepi32_epi8(v);
  else if constexpr ( N <= 4  && sizeof(U) == 1 )return convert(convert(v, as<upgrade_t<U>> {}), tgt);
  else if constexpr ( N == 8  && sizeof(U) == 1 && a512 ) return _mm256_cvtepi32_epi8(v);
  else if constexpr ( match(c_i, category::int32x16, category::uint32x16) && sizeof(U) == 2 ) return _mm512_cvtepi32_epi16(v);
  else if constexpr ( match(c_i, category::int32x16, category::uint32x16) && sizeof(U) == 1 ) return _mm512_cvtepi32_epi8(v);
  else return convert_slice(v, tgt);
}

//================================================================================================
// convert: (u)int16 -> U
//================================================================================================
template<integral_scalar_value T, width_type N, arithmetic_scalar_value U>
 wide<U, N> convert_impl(EVE_REQUIRES(sse2_), wide<T, N> v, as<U> tgt) noexcept
    requires(sizeof(T) == 2)
{
  constexpr auto c_i     = categorize<wide<T, N>>();
  constexpr auto c_o     = categorize<wide<U, N>>();
  constexpr auto a512    = current_api >= avx512;
  constexpr auto aavx2   = current_api >= avx2;
  constexpr auto a41     = current_api >= sse4_1;
  constexpr auto as3     = current_api >= ssse3;
  constexpr auto mi16x8  = match(c_i, category::int16x8,  category::uint16x8);
  constexpr auto mi16x16 = match(c_i, category::int16x16, category::uint16x16);
  constexpr auto mi16x32 = match(c_i, category::int16x32, category::uint16x32);
  constexpr auto mo8x16  = match(c_o, category::int8x16,  category::uint8x16);
  constexpr auto mo32x4  = match(c_o, category::int32x4,  category::uint32x4);
  constexpr auto mo32x8  = match(c_o, category::int32x8,  category::uint32x8);
  constexpr auto mo32x16 = match(c_o, category::int32x16, category::uint32x16);
  constexpr auto mo64x2  = match(c_o, category::int64x2,  category::uint64x2);
  constexpr auto mo64x4  = match(c_o, category::int64x4,  category::uint64x4);
  constexpr auto mo64x8  = match(c_o, category::int64x8,  category::uint64x8);

       if constexpr( mi16x8 && mo8x16 && a512                     ) return _mm_cvtepi16_epi8(v);
  else if constexpr( mi16x8 && mo8x16 && as3                      ) return convert_integers_shuffle(v, tgt);
  else if constexpr( mi16x8 && mo8x16                             ) return map(convert, v, tgt);
  else if constexpr( c_i == category::int16x8  && mo32x4 && a41   ) return _mm_cvtepi16_epi32(v);
  else if constexpr( c_i == category::uint16x8 && mo32x4 && a41   ) return _mm_cvtepu16_epi32(v);
  else if constexpr( c_i == category::int16x8  && mo32x8 && aavx2 ) return _mm256_cvtepi16_epi32(v);
  else if constexpr( c_i == category::uint16x8 && mo32x8 && aavx2 ) return _mm256_cvtepu16_epi32(v);
  else if constexpr( c_i == category::int16x8  && mo32x4          ) return _mm_unpacklo_epi16(v, _mm_srai_epi16(v,15));
  else if constexpr( c_i == category::uint16x8 && mo32x4          ) return _mm_unpacklo_epi16(v, zero(as(v)));
  else if constexpr( c_i == category::int16x8  && mo64x2 && a41   ) return _mm_cvtepi16_epi64(v);
  else if constexpr( c_i == category::uint16x8 && mo64x2 && a41   ) return _mm_cvtepu16_epi64(v);
  else if constexpr( c_i == category::int16x8  && mo64x4 && aavx2 ) return _mm256_cvtepi16_epi64(v);
  else if constexpr( c_i == category::uint16x8 && mo64x4 && aavx2 ) return _mm256_cvtepu16_epi64(v);
  else if constexpr( c_i == category::int16x8  && mo64x8 && a512  ) return _mm512_cvtepi16_epi64(v);
  else if constexpr( c_i == category::uint16x8 && mo64x8 && a512  ) return _mm512_cvtepu16_epi64(v);
  else if constexpr( c_i == category::int16x8  && c_o == category::float64x8 && a512 ) return convert(convert(v, as<std::int64_t> {}), tgt);
  else if constexpr( c_i == category::uint16x8 && c_o == category::float64x8 && a512 ) return convert(convert(v, as<std::int64_t> {}), tgt);
  else if constexpr (std::same_as<U, eve::float16_t>)
  {
    if constexpr (_::supports_fp16_vector_ops)
    {
      if      constexpr (c_i == category::int16x8  && c_o == category::float16x8)      return _mm_cvtepi16_ph(v);
      else if constexpr (c_i == category::int16x16 && c_o == category::float16x16)     return _mm256_cvtepi16_ph(v);
      else if constexpr (c_i == category::int16x32 && c_o == category::float16x32)     return _mm512_cvtepi16_ph(v);
      else if constexpr (c_i == category::uint16x8 && c_o == category::float16x8)      return _mm_cvtepu16_ph(v);
      else if constexpr (c_i == category::uint16x16 && c_o == category::float16x16)    return _mm256_cvtepu16_ph(v);
      else if constexpr (c_i == category::uint16x32 && c_o == category::float16x32)    return _mm512_cvtepu16_ph(v);
      else                                                                             return convert_impl(EVE_TARGETS(cpu_), v, tgt);
    }
    else if constexpr (_::supports_fp16_vector_conversion) return convert(convert(v, as<upgrade_t<element_type_t<T>>>{}), tgt);
    else                                                        return convert_impl(EVE_TARGETS(cpu_), v, tgt);
  }
  else if constexpr( mi16x8 && floating_scalar_value<U>          ) return convert(convert(v, as<upgrade_t<element_type_t<T>>> {}), tgt);
  else if constexpr( mi16x8 && sizeof(U) == 8                    ) return convert_integers_chain(v, tgt);
  else if constexpr( mi16x8 && (sizeof(U) >= 4) && N == 8 ) return convert_slice(v, tgt);
  else if constexpr( mi16x16 && match(c_o, category::float_)     ) return convert(convert(v, as<upgrade_t<element_type_t<T>>> {}), tgt);
  else if constexpr( mi16x16 && mo8x16 && a512                   ) return _mm256_cvtepi16_epi8(v);
  else if constexpr( c_i == category::int16x16 && mo32x16        ) return _mm512_cvtepi16_epi32(v);
  else if constexpr( c_i == category::uint16x16 && mo32x16       ) return _mm512_cvtepu16_epi32(v);
  else if constexpr( mi16x16                                     ) return convert_slice(v, tgt);
  else if constexpr( mi16x32 && sizeof(U) == 1                   ) return _mm512_cvtepi16_epi8(v);
  else if constexpr( mi16x32                                     ) return convert_slice(v, tgt);
  else return convert_impl(EVE_TARGETS(cpu_), v, tgt);
}

//================================================================================================
// convert: (u)int8 -> U
//================================================================================================
template<integral_scalar_value T, width_type N, arithmetic_scalar_value U>
 wide<U, N> convert_impl(EVE_REQUIRES(sse2_), wide<T, N> v, as<U> tgt) noexcept
    requires(sizeof(T) == 1)
{
  constexpr auto c_i     = categorize<wide<T, N>>();
  constexpr auto c_o     = categorize<wide<U, N>>();
  constexpr auto aavx2   = current_api >= avx2;
  constexpr auto a41     = current_api >= sse4_1;
  constexpr auto mi8x16  = match(c_i, category::int8x16,  category::uint8x16);
  constexpr auto mo16x8  = match(c_o, category::int16x8,  category::uint16x8);
  constexpr auto mo16x16 = match(c_o, category::int16x16, category::uint16x16);
  constexpr auto mo16x32 = match(c_o, category::int16x32, category::uint16x32);
  constexpr auto mo32x4  = match(c_o, category::int32x4,  category::uint32x4);
  constexpr auto mo32x8  = match(c_o, category::int32x8,  category::uint32x8);
  constexpr auto mo32x16 = match(c_o, category::int32x16, category::uint32x16);
  constexpr auto mo64x2  = match(c_o, category::int64x2,  category::uint64x2);
  constexpr auto mo64x4  = match(c_o, category::int64x4,  category::uint64x4);
  constexpr auto mo64x8  = match(c_o, category::int64x8,  category::uint64x8);

  using d_t = as<downgrade_t<element_type_t<U>>>;
  using t_t =
      _::conditional_t<std::is_signed_v<T>, as_integer_t<U, signed>, as_integer_t<U, unsigned>>;

       if constexpr ( match(c_o, category::float_)                  ) return convert(convert(v, as<t_t> {}), tgt);
  else if constexpr ( c_i == category::int8x16  && mo16x8 && a41    ) return _mm_cvtepi8_epi16(v);
  else if constexpr ( c_i == category::int8x16  && mo16x16 && aavx2 ) return _mm256_cvtepi8_epi16(v);
  else if constexpr ( c_i == category::uint8x16 && mo16x8 && a41    ) return _mm_cvtepu8_epi16(v);
  else if constexpr ( c_i == category::uint8x16 && mo16x16 && aavx2 ) return _mm256_cvtepu8_epi16(v);
  else if constexpr ( c_i == category::int8x32  && mo16x32          ) return _mm512_cvtepi8_epi16(v);
  else if constexpr ( c_i == category::uint8x32 && mo16x32          ) return _mm512_cvtepu8_epi16(v);
  else if constexpr ( c_i == category::int8x16  && mo32x4 && a41    ) return _mm_cvtepi8_epi32(v);
  else if constexpr ( c_i == category::int8x16  && mo32x8 && aavx2  ) return _mm256_cvtepi8_epi32(v);
  else if constexpr ( c_i == category::int8x16  && mo32x16          ) return _mm512_cvtepi8_epi32(v);
  else if constexpr ( c_i == category::uint8x16 && mo32x4 && a41    ) return _mm_cvtepu8_epi32(v);
  else if constexpr ( c_i == category::uint8x16 && mo32x8 && aavx2  ) return _mm256_cvtepu8_epi32(v);
  else if constexpr ( c_i == category::uint8x16 && mo32x16          ) return _mm512_cvtepu8_epi32(v);
  else if constexpr ( c_i == category::int8x16  && mo64x2 && a41    ) return _mm_cvtepi8_epi64(v);
  else if constexpr ( c_i == category::int8x16  && mo64x4 && aavx2  ) return _mm256_cvtepi8_epi64(v);
  else if constexpr ( c_i == category::int8x16  && mo64x8           ) return _mm512_cvtepi8_epi64(v);
  else if constexpr ( c_i == category::int8x16  && mo16x8           ) return _mm_srai_epi16(_mm_unpacklo_epi8(v, v),8);
  else if constexpr ( c_i == category::int8x16  && mo32x4           )
  {
    auto w = _mm_unpacklo_epi8(v,v);
    return _mm_srai_epi32(_mm_unpacklo_epi16(w,w),24);
  }
  else if constexpr ( c_i == category::uint8x16 && mo64x2 && a41   ) return _mm_cvtepu8_epi64(v);
  else if constexpr ( c_i == category::uint8x16 && mo64x4 && aavx2 ) return _mm256_cvtepu8_epi64(v);
  else if constexpr ( c_i == category::uint8x16 && mo64x8          ) return _mm512_cvtepu8_epi64(v);
  else if constexpr ( c_i == category::uint8x16 && mo16x8          ) return _mm_unpacklo_epi8(v, zero(as(v)));
  else if constexpr ( c_i == category::uint8x16 && mo32x4          ) return convert(convert(v, d_t {}), tgt);
  else if constexpr ( mi8x16 && mo64x2                             ) return convert(convert(v, d_t {}), tgt);
  else if constexpr ( mi8x16 && mo64x4                             ) return convert(convert(v, d_t {}), tgt);
  else if constexpr ( mi8x16 && (sizeof(U) * N >= 16)              ) return convert_slice(v, tgt);
  else if constexpr ( mi8x16                                       ) return convert_impl(EVE_TARGETS(cpu_), v, tgt);
  else                                                               return convert_slice(v, tgt);
}
}
