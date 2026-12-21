//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/compress/compress_meta.hpp>
#include <eve/module/core/regular/convert.hpp>
#include <eve/module/core/regular/count_true.hpp>
#include <eve/module/core/regular/logical_and.hpp>

EVE_NAMESPACE::_
{
  template<typename T, typename U, width_type N>
  wide<T, N> do_compress_sve(wide<T, N> v, logical<wide<U, N>> mask) noexcept
  {
    if constexpr ( sizeof(T) < 4 )
    {
      // currently incorrect, fixed later
      auto bigger = do_compress_sve(eve::convert(v, eve::as<std::int32_t>{}), mask);
      return eve::convert(bigger, eve::as<T>{});
    }
    else return svcompact(convert(mask, as<logical<T>>{}), v);
  }

  template<callable_options O, typename T, typename U, width_type N>
  auto compress_using_native_(EVE_REQUIRES(sve_),
                              O const& opts,
                              wide<T, N> v,
                              logical<wide<U, N>> mask) noexcept
    requires (sve_abi<abi_t<T, N>> && N <= max_compress_len<T>())
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    if constexpr ( !C::is_complete )
    {
      return compress_using_native(v, mask && opts[condition_key].mask(as(mask)));
    }
    else
    {
      kumi::tuple cur {do_compress_sve(v, mask), count_true(mask)};
      return kumi::array{ cur };
    }
  }
}
