//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/compress/compress_meta.hpp>
#include <eve/module/core/compress/detail/compress_using_bmi.hpp>
#include <eve/module/core/compress/detail/compress_using_masks.hpp>
#include <eve/module/core/compress/detail/compress_using_native.hpp>
#include <eve/module/core/compress/detail/compress_using_switch.hpp>
#include <eve/module/core/constant/zero.hpp>
#include <eve/module/core/regular/bit_cast.hpp>
#include <eve/module/core/regular/convert.hpp>
#include <eve/traits/as_translation.hpp>
#include <eve/types/top_bits.hpp>

EVE_NAMESPACE::_
{
  template<typename L> struct compress_bits_to_logical
  {
    template<typename T, width_type N>
    auto operator()(kumi::tuple<wide<T, N>, std::ptrdiff_t> bits_offset)
    {
      auto [bits, offset] = bits_offset;

      eve::as_wide_t<eve::element_type_t<L>, N> r;

      if constexpr( abi_t<T, N>::is_wide_logical ) r = bit_cast(bits, as(r));
      else r = bit_cast(to_logical(bits), as(r));

      return kumi::tuple {r, offset};
    }
  };

  template<relative_conditional_expr C, simd_value T, logical_simd_value L>
  compress_result_for<T> compress_emulated(C c, T v, L mask) noexcept
  {
    std::ptrdiff_t first = c.offset(as(v));
    std::ptrdiff_t last  = first + c.count(as(v));

    T              res;
    std::ptrdiff_t o = 0;

    for( std::ptrdiff_t i = first; i != last; ++i )
    {
      res.set(o, v.get(i));
      o += mask.get(i);
    }

    return {kumi::tuple {res, o}};
  }

  /*
   * If we are going to split masks, it is better to convert them up first.
   * Convert is quite cheap and then the split will be trivial.
   */
  template<typename T, width_type N, typename U>
  auto compress_widen_mask(logical<wide<U, N>> mask, as<wide<T, N>>) noexcept
  {
    constexpr std::ptrdiff_t len = compress_len_for<wide<T, N>>();
    constexpr std::size_t    w   = sizeof(U) * max_native_width_v<U> / len;

    if constexpr( N == len || sizeof(U) >= w ) return mask;
    else return convert(mask, as<logical<make_integer_t<w, unsigned>>>{});
  }

  template<callable_options O, simd_value T, logical_simd_value L>
  auto compress_impl(O const& opts, T v, L mask) noexcept
  {
    using C   = rbr::result::fetch_t<condition_key, O>;
    using e_t = element_type_t<T>;

    auto c = opts[condition_key];

    constexpr bool use_native = current_api >= avx512 || current_api >= sve || current_api >= rvv;
    constexpr bool use_bmi    = T::size() >= 4 && x86_supports_bmi_well;
    constexpr bool use_switch = current_api < ssse3;

    if constexpr( has_plain_translation<element_type_t<T>> )
    {
      auto translate_back = [](auto chunk)
      {
        auto [part, count] = chunk;
        return kumi::tuple{translate_into(part, as<compress_wide_for<T>>{}), count};
      };
      return kumi::map(translate_back, compress[c](translate(v), mask));
    }
    else if constexpr( C::is_complete && !C::is_inverted )
    {
      using r_t     = compress_result_for<T>;
      using chunk_t = kumi::element_t<0, r_t>;
      return kumi::fill<kumi::size_v<r_t>>(chunk_t{zero(as<kumi::element_t<0, chunk_t>>{}), 0});
    }
    else if constexpr( emulated_abi<T> ) return compress_emulated(c, v, mask);
    else if constexpr( emulated_abi<L> )
    {
      return compress[c](v, convert(mask, as<element_type_t<as_logical_t<T>>>{}));
    }
    else if constexpr( std::signed_integral<e_t> )
    {
      auto to_signed = [](auto chunk)
      {
        auto [part, count] = chunk;
        return kumi::tuple{bit_cast(part, as<as_wide_t<e_t, decltype(part)::size()>>{}), count};
      };
      return kumi::map(to_signed, compress[c](bit_cast(v, as<as_uinteger_t<T>>{}), mask));
    }
    else if constexpr( logical_simd_value<T> )
    {
      return kumi::map(compress_bits_to_logical<T>{}, compress[c](v.bits(), mask));
    }
    else if constexpr( use_native ) return compress_using_native[c](v, compress_widen_mask(mask, as(v)));
    else if constexpr( use_bmi    ) return compress_using_bmi(v, top_bits {mask, c});
    else if constexpr( use_switch ) return compress_using_switch[c](v, compress_widen_mask(mask, as(v)));
    else                            return compress_using_masks[c](v, compress_widen_mask(mask, as(v)));
  }

  template<callable_options O, simd_value T, logical_simd_value L>
  auto compress_(EVE_REQUIRES(cpu_), O const& opts, T v, L mask) noexcept
  {
    using r_t = compress_result_for<T>;

    auto res = compress_impl(opts, v, translate(mask));

    if constexpr( std::same_as<decltype(res), r_t> ) return res;
    else
    {
      static_assert(std::same_as<decltype(res), r_t>,
                    "[eve::compress] INTERNAL ERROR: result is not compress_result_for<T>");
    }
  }
}
