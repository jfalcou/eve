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
  template<callable_options O, signed_scalar_value T, width_type N>
  wide<T, N> minus_(EVE_REQUIRES(rvv_), O const& o, wide<T, N> v) noexcept
  requires (rvv_abi<abi_t<T, N>> && !O::contains(mod))
  {
    if      constexpr (std::same_as<T, eve::float16_t> && !_::supports_fp16_vector_ops) return minus.behavior(cpu_{}, o, v);
    else if constexpr (O::contains(saturated) && std::integral<T>)                    return wide<T, N>(__riscv_vssub(wide<T, N>(0), v, N));
    else if constexpr (floating_value<T>)                                              return wide<T, N>(__riscv_vfneg(v, N));
    else                                                                               return wide<T, N>(__riscv_vneg(v, N));
  }

  template<callable_options O, conditional_expr C, signed_scalar_value T, width_type N>
  wide<T, N> minus_(EVE_REQUIRES(rvv_), C const& cx, O const& o, wide<T, N> v) noexcept
  requires (rvv_abi<abi_t<T, N>> && !O::contains(mod))
  {
    if constexpr (C::is_complete && !C::is_inverted) return alternative(cx, v, as(v));
    else if constexpr (  C::is_complete || !std::constructible_from<as_logical_t<wide<T, N>>, decltype(cx.mask(as(v)))>
                      || (std::same_as<T, eve::float16_t> && !_::supports_fp16_vector_ops))
    {
      return minus[o][cx].retarget(cpu_{}, v);
    }
    else
    {
      wide<T, N> src = alternative(cx, v, as(v));
      auto       m   = expand_mask(cx, as(v));

      if      constexpr (O::contains(saturated) && std::integral<T>) return wide<T, N>(__riscv_vssub_mu(m, src, wide<T, N>(0), v, N));
      else if constexpr (floating_value<T>)                         return wide<T, N>(__riscv_vfneg_mu(m, src, v, N));
      else                                                          return wide<T, N>(__riscv_vneg_mu(m, src, v, N));
    }
  }
}
