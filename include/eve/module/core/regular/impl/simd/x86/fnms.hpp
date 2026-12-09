//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/abi.hpp>
#include <eve/detail/category.hpp>
#include <eve/forward.hpp>
#include <eve/module/core/regular/fms.hpp>

#include <type_traits>

EVE_NAMESPACE::_
{
  template<typename T, width_type N, callable_options O>
   wide<T, N> fnms_(EVE_REQUIRES(sse2_),
                                   O const& opts,
                                   wide<T, N> const& a,
                                   wide<T, N> const& b,
                                   wide<T, N> const& c) noexcept
  requires x86_abi<abi_t<T, N>>
  {
    constexpr auto cat = categorize<wide<T, N>>();
    // Integral don't do anything special ----
    if constexpr( std::integral<T> ) return fnms.behavior(cpu_{}, opts, a, b, c);
    // UPPER LOWER  ----
    else if constexpr(O::contains(lower) || O::contains(upper))
    {
      if(!O::contains(strict))
      {
        if constexpr(current_api >= avx512 && x86_isa_::avx512_use_zmm)
        {
          auto constexpr dir =(O::contains(lower) ? _MM_FROUND_TO_NEG_INF : _MM_FROUND_TO_POS_INF) |_MM_FROUND_NO_EXC;
          if      constexpr  ( cat == category::float64x8  ) return  _mm512_fnmsub_round_pd (a, b, c, dir);
          else if constexpr  ( cat == category::float32x16 ) return  _mm512_fnmsub_round_ps (a, b, c, dir);
          else if constexpr  ( cat == category::float64x4 ||  cat == category::float64x2 ||
                               cat == category::float32x8 ||  cat == category::float32x4 || cat == category::float32x2)
          {
            auto aa = eve::combine(a, a);
            auto bb = eve::combine(b, b);
            auto cc = eve::combine(c, c);
            auto aabbcc = fnms[opts](aa, bb, cc);
            return  slice(aabbcc, eve::upper_);
          }
          else                                             return fnms.behavior(cpu_{}, opts, a, b, c);
        }
        else                                               return fnms.behavior(cpu_{}, opts, a, b, c);
      }
      else                                                 return fnms.behavior(cpu_{}, opts, a, b, c);
    }    // PEDANTIC ---
    else if constexpr(O::contains(pedantic) )
    {
      if constexpr( eve::current_abi_type::supports_fma3 ) return fnms(a, b, c);
      else                          return fnms.behavior(cpu_{}, opts, a, b, c);
    }
    // REGULAR ---
    // we don't care about PROMOTE as we only accept similar types.
    else
    {

      if      constexpr( cat == category::float64x8  )  return _mm512_fnmsub_pd(a, b, c);
      else if constexpr( cat == category::float32x16 )  return _mm512_fnmsub_ps(a, b, c);
      else  if constexpr ( match(cat, category::float16))
      {
        if      constexpr (!_::supports_fp16_vector_ops) return apply_fp16_as_fp32(fnms, a, b, c);
        else if constexpr (cat == category::float16x32)       return _mm512_fnmsub_ph(a, b, c);
        else if constexpr (cat == category::float16x16)       return _mm256_fnmsub_ph(a, b, c);
        else if constexpr (cat == category::float16x8)        return _mm_fnmsub_ph(a, b, c);
      }
      else if constexpr( eve::current_abi_type::supports_fma3)
      {
        if      constexpr( cat == category::float64x4 ) return _mm256_fnmsub_pd(a, b, c);
        else if constexpr( cat == category::float64x2 ) return _mm_fnmsub_pd   (a, b, c);
        else if constexpr( cat == category::float32x8 ) return _mm256_fnmsub_ps(a, b, c);
        else if constexpr( cat == category::float32x4 ) return _mm_fnmsub_ps   (a, b, c);
      }
      else return fnms.behavior(cpu_{}, opts, a, b, c);
    }
  }


  template<typename T, width_type N, conditional_expr C, callable_options O>
   wide<T, N> fnms_( EVE_REQUIRES(avx512_),
                                    C const& mask,
                                    O const&opts
                                  , wide<T, N> const& a,
                                    wide<T, N> const& b,
                                    wide<T, N> const& c
      )
  noexcept requires x86_abi<abi_t<T, N>>
  {
    // NOTE: As those masked version are at the AVX512 level, they will always uses a variant of
    // hardware VMADD, thus ensuring the pedantic behavior by default, hence why we don't care about
    // PEDANTIC. As usual, we don't care about PROMOTE as we only accept similar types.

    if      constexpr( C::is_complete )               return alternative(mask, a, as(a));
    else if constexpr( !C::has_alternative )
    {
      constexpr auto              cx = categorize<wide<T, N>>();
      auto src = alternative(mask, a, as<wide<T, N>> {});
      [[maybe_unused]] auto const m  = expand_mask(mask, as(a)).storage().value;

      // Integral don't do anything special ----
      if constexpr( std::integral<T> ) return fnms[opts][mask].retarget(cpu_{}, a, b, c);
      // UPPER LOWER  ----
      else if constexpr(O::contains(lower) || O::contains(upper))
      {
        if constexpr(!O::contains(strict) && x86_isa_::avx512_use_zmm)
        {
          auto constexpr dir =(O::contains(lower) ? _MM_FROUND_TO_NEG_INF : _MM_FROUND_TO_POS_INF) |_MM_FROUND_NO_EXC;
          if      constexpr  ( cx == category::float64x8  ) return  _mm512_mask_fnmsub_round_pd (a, m, b, c, dir);
          else if constexpr  ( cx == category::float32x16 ) return  _mm512_mask_fnmsub_round_ps (a, m, b, c, dir);
          else if constexpr  ( cx == category::float64x4 ||  cx == category::float64x2 ||
                                cx == category::float32x8 ||  cx == category::float32x4 || cx == category::float32x2)
          {
            auto aa = eve::combine(a, a);
            auto bb = eve::combine(b, b);
            auto cc = eve::combine(c, c);
            auto aabbcc = fnms[opts](aa, bb, cc);
            auto s =  slice(aabbcc, eve::upper_);
            return if_else(mask,s,src);
          }
          else                                             return fnms[opts][mask].retarget(cpu_{}, a, b, c);
        }
        else                                                return fnms[opts][mask].retarget(cpu_{}, a, b, c);
      }
      if ((O::contains(lower) || O::contains(upper))&& floating_value<T>) return if_else(mask, eve::fnms[opts](a, b, c), a);
      else if constexpr( cx == category::float32x16 ) return _mm512_mask_fnmsub_ps(a, m, b, c);
      else if constexpr( cx == category::float64x8  ) return _mm512_mask_fnmsub_pd(a, m, b, c);
      else if constexpr( cx == category::float32x8  ) return _mm256_mask_fnmsub_ps(a, m, b, c);
      else if constexpr( cx == category::float64x4  ) return _mm256_mask_fnmsub_pd(a, m, b, c);
      else if constexpr( cx == category::float32x4  ) return _mm_mask_fnmsub_ps   (a, m, b, c);
      else if constexpr( cx == category::float64x2  ) return _mm_mask_fnmsub_pd   (a, m, b, c);
      else if constexpr ( match(cx, category::float16))
      {
        if      constexpr (!_::supports_fp16_vector_ops) return apply_fp16_as_fp32_masked(fnms, mask, a, b, c);
        else if constexpr (cx == category::float16x32)        return _mm512_mask_fnmsub_ph(a,m,b,c);
        else if constexpr (cx == category::float16x16)        return _mm256_mask_fnmsub_ph(a,m,b,c);
        else if constexpr (cx == category::float16x8)         return _mm_mask_fnmsub_ph(a,m,b,c);
      }
       // No rounding issue with integers, so we just mask over regular FMA
      else                                            return if_else(mask, eve::fnms(a, b, c), a);
    }
    else                                              return if_else(mask, eve::fnms[opts](a, b, c), alternative(mask, a, as(a)));
  }
}
