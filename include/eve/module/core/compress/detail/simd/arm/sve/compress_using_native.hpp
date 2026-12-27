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
  template<callable_options O, typename T, typename U, width_type N>
  auto compress_using_native_(EVE_REQUIRES(sve_),
                              O const& opts,
                              wide<T, N> v,
                              logical<wide<U, N>> mask) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;
    static_assert(!C::is_complete || C::is_inverted, "compress_using_native: ignore_all has to be handled by the caller");

    [[maybe_unused]] auto c = opts[condition_key];

    // svcompact is only for 4 and 8 bytes
    using compress_as_t = _::conditional_t<sizeof(T) < 4, std::uint32_t, T>;

    // Bigger mask elements take more registers: converting those before the ignore.
    if constexpr( !C::is_complete && sizeof(U) <= sizeof(compress_as_t) )
    {
      return compress_using_native[opts.drop(condition_key)](v, mask && c.mask(as(mask)));
    }
    else if constexpr( !std::same_as<U, compress_as_t> )
    {
      return compress_using_native[c](v, convert(mask, as<logical<compress_as_t>> {}));
    }
    else if constexpr( sizeof(T) < 4 )
    {
      auto bits = bit_cast(v, as<as_uinteger_t<wide<T, N>>> {});
      return compress_change_elements(compress_using_native(convert(bits, as<compress_as_t> {}), mask), as(v));
    }
    else if constexpr( aggregated_abi<wide<T, N>> )
    {
      auto [l, h]   = v.slice();
      auto [ml, mh] = mask.slice();
      return kumi::cat(compress_using_native(l, ml), compress_using_native(h, mh));
    }
    else
    {
      wide<T, N>  compressed = svcompact(mask, v);
      kumi::tuple cur {compressed, count_true(mask)};
      return kumi::array {cur};
    }
  }
}
