//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/regular/convert.hpp>
#include <eve/module/core/regular/count_true.hpp>

EVE_NAMESPACE::_
{
  template <typename U, width_type N>
  struct do_compress_sve
  {
    eve::logical<eve::wide<U, N>> mask;

    template <typename T>
    wide<T, N> operator()(wide<T, N> v) const
      requires ( sizeof(T) < 4 )
    {
      auto bigger = operator()(eve::convert(v, eve::as<std::int32_t>{}));
      return eve::convert(bigger, eve::as<T>{});
    }

    template <typename T>
    wide<T, N> operator()(wide<T, N> v) const
    {
      return svcompact(convert(mask, as<logical<T>>{}), v);
    }
  };

  template<typename T, width_type N> constexpr bool compress_sve_should_split()
  {
    // We can compress 1 full register of at least 4 bytes elements.
    if (sizeof(T) == 1U                   ) return N > eve::max_native_width_v<std::int32_t> / 4;
    if (sizeof(T) == 2U || sizeof(T) == 8U) return N > eve::max_native_width_v<std::int32_t> / 2;
    return N > eve::max_native_width_v<std::int32_t>;
  }

  template<relative_conditional_expr C, typename T, typename U, width_type N>
  auto compress_(EVE_SUPPORTS(sve_), C c, wide<T, N> v, logical<wide<U, N>> mask) noexcept
  {
    static_assert(!eve::product_type<T>, "eve::compress does not support product types, compress each field separately");
    if constexpr( C::is_complete && !C::is_inverted ) return compress_(EVE_RETARGET(cpu_), c, v, mask);
    else if constexpr ( !C::is_complete )
    {
      return compress(ignore_none, v, mask && c.mask(as(mask)));
    }
    else if constexpr ( compress_sve_should_split<T, N>() )
    {
      auto [lo, hi]   = v.slice();
      auto [mlo, mhi] = mask.slice();
      return kumi::cat(compress(ignore_none, lo, mlo), compress(ignore_none, hi, mhi));
    }
    else
    {
      v = do_compress_sve<U, N>{mask}(v);
      kumi::tuple cur {v, count_true(mask)};
      return kumi::tuple<decltype(cur)>{ cur };
    }
  }
}
