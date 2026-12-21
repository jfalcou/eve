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

EVE_NAMESPACE::_
{
  template<typename T, typename U, width_type N>
  wide<T, N> do_compress_sve(wide<T, N> v, logical<wide<U, N>> mask) noexcept
  {
    constexpr auto c = categorize<wide<T, N>>();

    if constexpr ( match(c, category::float16) )
    {
      auto bits = bit_cast(v, as<wide<std::uint16_t, N>>{});
      return bit_cast(do_compress_sve(bits, mask), as(v));
    }
    else if constexpr ( sizeof(T) < 4 )
    {
      auto bigger = do_compress_sve(eve::convert(v, eve::as<std::int32_t>{}), mask);
      return eve::convert(bigger, eve::as<T>{});
    }
    else return svcompact(convert(mask, as<logical<T>>{}), v);
  }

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
      kumi::tuple cur {do_compress_sve(v, mask), count_true(mask)};
      return kumi::array{ cur };
    }
  }
}
