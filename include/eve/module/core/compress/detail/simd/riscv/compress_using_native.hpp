//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once
#include <eve/conditional.hpp>
#include <eve/module/core/regular/convert.hpp>
#include <eve/module/core/regular/count_true.hpp>
#include <eve/module/core/regular/logical_and.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, typename T, typename U, width_type N>
  auto compress_using_native_(EVE_REQUIRES(rvv_),
                              O const& opts,
                              wide<T, N> v,
                              logical<wide<U, N>> mask) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;
    static_assert(!C::is_complete || C::is_inverted, "compress_using_native: ignore_all has to be handled by the caller");

    if constexpr( aggregated_abi<wide<T, N>> && !C::is_complete )
    {
      return compress_using_native[opts.drop(condition_key)](v, mask && opts[condition_key].mask(as(mask)));
    }
    else if constexpr( aggregated_abi<wide<T, N>> )
    {
      auto [l, h]   = v.slice();
      auto [ml, mh] = convert(mask, as<logical<T>> {}).slice();
      return kumi::cat(compress_using_native(l, ml), compress_using_native(h, mh));
    }
    else
    {
      logical<wide<T, N>> real_mask = convert(mask, as<logical<T>> {});
      if constexpr( !C::is_complete )
      {
        auto c_mask = expand_mask(opts[condition_key], as<wide<T, N>> {});
        real_mask   = __riscv_vmand(c_mask, real_mask, N);
      }
      wide<T, N>  compressed = __riscv_vcompress(v, real_mask, N);
      kumi::tuple cur {compressed, count_true(real_mask)};
      return kumi::array {cur};
    }
  }
}
