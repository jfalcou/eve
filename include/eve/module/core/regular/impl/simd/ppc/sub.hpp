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
#include <eve/detail/overload.hpp>
#include <eve/forward.hpp>
#include <eve/module/core/regular/bit_cast.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, width_type N>
   auto sub_(EVE_REQUIRES(vmx_), O const& opts, wide<T, N> a, wide<T, N> b) noexcept
  requires (ppc_abi<abi_t<T, N>> && !O::contains(mod))
  {
    if constexpr(O::contains(left))
    {
      return sub[opts.drop(left)](b, a);
    }
    else if constexpr( O::contains_any(lower, upper, widen) || (O::contains(saturated) && std::integral<T>))
      return sub.behavior(cpu_{}, opts, a, b);
    else if constexpr( std::integral<T> && sizeof(T) == 8 && !(current_api >= vsx_2_07) )
    {
      using u32x4   = typename wide<T, N>::template rebind<std::uint32_t, 4>;
      auto const x  = bit_cast(a, as<u32x4> {}).storage();
      auto const y  = bit_cast(b, as<u32x4> {}).storage();
      auto const bw = vec_sld(vec_xor(vec_subc(x, y), u32x4 {1}.storage()), u32x4 {0}.storage(), 4);
      auto const hi = vec_and(bw, u32x4 {~0u, 0u, ~0u, 0u}.storage());
      return bit_cast(u32x4 {vec_sub(vec_sub(x, y), hi)}, as(a));
    }
    else
      return wide<T, N>(vec_sub(a.storage(), b.storage()));
  }
}
