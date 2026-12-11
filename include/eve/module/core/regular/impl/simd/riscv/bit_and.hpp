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

EVE_NAMESPACE::_
{
  template<callable_options O, typename T, width_type N>
  wide<T, N> bit_and_(EVE_REQUIRES(rvv_), O const&, wide<T, N> a, wide<T, N> b) noexcept
  requires rvv_abi<abi_t<T, N>>
  {
    using i_t = wide<as_integer_t<T, unsigned>, N>;
    constexpr auto tgt = as<i_t>();
    return bit_cast(i_t(__riscv_vand(bit_cast(a, tgt), bit_cast(b, tgt), N)), as(a));
  }

  template<callable_options O, conditional_expr C, typename T, width_type N>
  wide<T, N> bit_and_(EVE_REQUIRES(rvv_), C const& cx, O const& o, wide<T, N> a, wide<T, N> b) noexcept
  requires rvv_abi<abi_t<T, N>>
  {
    using i_t = wide<as_integer_t<T, unsigned>, N>;
    constexpr auto tgt = as<i_t>();

    if constexpr (C::is_complete && !C::is_inverted) return alternative(cx, a, as(a));
    else if constexpr (C::is_complete || !std::constructible_from<as_logical_t<i_t>, decltype(cx.mask(tgt))>)
    {
      return bit_and[o][cx].retarget(cpu_{}, a, b);
    }
    else
    {
      i_t  src = bit_cast(alternative(cx, a, as(a)), tgt);
      auto m   = expand_mask(cx, tgt);
      return bit_cast(i_t(__riscv_vand_mu(m, src, bit_cast(a, tgt), bit_cast(b, tgt), N)), as(a));
    }
  }
}
