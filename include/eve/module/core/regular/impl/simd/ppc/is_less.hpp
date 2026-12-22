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
#include <eve/module/core/regular/bit_cast.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, width_type N>
   logical<wide<T, N>> is_less_(EVE_REQUIRES(vmx_), O const& opts, wide<T, N> a, wide<T, N> b) noexcept
    requires ppc_abi<abi_t<T, N>>
  {
    if constexpr (O::contains(definitely)) return is_less.behavior(cpu_{}, opts, a, b);
    else if constexpr( std::integral<T> && sizeof(T) == 8 && !(current_api >= vsx_2_07) )
    {
      using u32x4   = typename wide<T, N>::template rebind<std::uint32_t, 4>;
      using i32x4   = typename wide<T, N>::template rebind<std::int32_t, 4>;
      using u8x16   = typename wide<T, N>::template rebind<std::uint8_t, 16>;
      auto const x  = bit_cast(a, as<u32x4> {}).storage();
      auto const y  = bit_cast(b, as<u32x4> {}).storage();
      auto const gu = vec_cmpgt(y, x);
      auto       gh = gu;
      if constexpr( std::is_signed_v<T> )
        gh = vec_cmpgt(bit_cast(b, as<i32x4> {}).storage(), bit_cast(a, as<i32x4> {}).storage());
      auto const t = vec_or(gh, vec_and(vec_cmpeq(x, y), vec_sld(gu, gu, 4)));
      auto const s = u8x16 {0, 1, 2, 3, 0, 1, 2, 3, 8, 9, 10, 11, 8, 9, 10, 11};
      return bit_cast(logical<u32x4> {vec_perm(t, t, s.storage())}, as<logical<wide<T, N>>> {});
    }
    else return logical<wide<T, N>>(vec_cmplt(a.storage(), b.storage()));
  }
}
