//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/module/core/regular/bit_cast.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, width_type N>
   logical<wide<T, N>> is_not_equal_(EVE_REQUIRES(vmx_), O const& opts, wide<T, N> a, wide<T, N> b) noexcept
    requires ppc_abi<abi_t<T, N>>
  {
    if constexpr (O::contains_any(definitely, numeric)) return is_not_equal.behavior(cpu_{}, opts, a, b);
    else if constexpr( std::integral<T> && sizeof(T) == 8 && !(current_api >= vsx_2_07) )
    {
      using u32x4  = typename wide<T, N>::template rebind<std::uint32_t, 4>;
      using u8x16  = typename wide<T, N>::template rebind<std::uint8_t, 16>;
      auto const x = bit_cast(a, as<u32x4> {}).storage();
      auto const y = bit_cast(b, as<u32x4> {}).storage();
      auto const e = vec_cmpeq(x, y);
      auto const s = u8x16 {4, 5, 6, 7, 0, 1, 2, 3, 12, 13, 14, 15, 8, 9, 10, 11};
      auto const r = vec_and(e, vec_perm(e, e, s.storage()));
      return bit_cast(logical<u32x4> {vec_nor(r, r)}, as<logical<wide<T, N>>> {});
    }
    else return logical<wide<T, N>>(vec_cmpne(a.storage(), b.storage()));
  }
}
