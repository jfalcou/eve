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
#include <eve/module/core/regular/logical_and.hpp>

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
      // currently incorrect, fixed later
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

  template<callable_options O, typename T, typename U, width_type N>
  auto compress_using_native_(EVE_REQUIRES(sve_),
                              O const& opts,
                              wide<T, N> v,
                              logical<wide<U, N>> mask) noexcept
    requires sve_abi<abi_t<T, N>>
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    if constexpr ( !C::is_complete )
    {
      return compress_using_native(v, mask && opts[condition_key].mask(as(mask)));
    }
    else if constexpr ( compress_sve_should_split<T, N>() )
    {
      auto [lo, hi]   = v.slice();
      auto [mlo, mhi] = mask.slice();
      return kumi::cat(compress_using_native(lo, mlo), compress_using_native(hi, mhi));
    }
    else
    {
      v = do_compress_sve<U, N>{mask}(v);
      kumi::tuple cur {v, count_true(mask)};
      return kumi::array{ cur };
    }
  }
}
