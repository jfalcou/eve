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
#include <eve/traits/apply_fp16.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, width_type N>
  auto sub_(EVE_REQUIRES(rvv_), O const& opts, wide<T, N> a, wide<T, N> b) noexcept
  requires (rvv_abi<abi_t<T, N>> && !O::contains(mod))
  {
    constexpr auto c = categorize<wide<T, N>>();

    if constexpr (match(c, category::float16) && !_::supports_fp16_vector_ops && !O::contains(widen))
    {
      if constexpr (O::contains_any(lower, upper)) return _::map(sub[opts], a, b);
      else                                         return apply_fp16_as_fp32(sub[opts], a, b);
    }
    else if constexpr (O::contains(left))
    {
      return sub[opts.drop(left)](b, a);
    }
    else if constexpr (O::contains(widen) || (O::contains_any(lower, upper) && floating_value<T>))
    {
      return sub.behavior(cpu_{}, opts, a, b);
    }
    else if constexpr (O::contains(saturated) && match(c, category::int_))  return wide<T, N>(__riscv_vssub(a, b, N));
    else if constexpr (O::contains(saturated) && match(c, category::uint_)) return wide<T, N>(__riscv_vssubu(a, b, N));
    else if constexpr (match(c, category::float_))                          return wide<T, N>(__riscv_vfsub(a, b, N));
    else                                                                    return wide<T, N>(__riscv_vsub(a, b, N));
  }

  template<callable_options O, conditional_expr C, arithmetic_scalar_value T, width_type N>
  auto sub_(EVE_REQUIRES(rvv_), C const& cx, O const& opts, wide<T, N> a, wide<T, N> b) noexcept
  requires (rvv_abi<abi_t<T, N>> && !O::contains(mod))
  {
    constexpr auto c = categorize<wide<T, N>>();

    if constexpr (O::contains(widen)) return sub[opts][cx].retarget(cpu_{}, a, b);
    else if constexpr (C::is_complete && !C::is_inverted) return alternative(cx, a, as(a));
    else if constexpr (  C::is_complete || !std::constructible_from<as_logical_t<wide<T, N>>, decltype(cx.mask(as(a)))>
                      || O::contains(left)
                      || (O::contains_any(lower, upper) && floating_value<T>)
                      || (match(c, category::float16) && !_::supports_fp16_vector_ops))
    {
      return sub[opts][cx].retarget(cpu_{}, a, b);
    }
    else
    {
      wide<T, N> src = alternative(cx, a, as(a));
      auto       m   = expand_mask(cx, as(a));

      if      constexpr (O::contains(saturated) && match(c, category::int_))  return wide<T, N>(__riscv_vssub_mu(m, src, a, b, N));
      else if constexpr (O::contains(saturated) && match(c, category::uint_)) return wide<T, N>(__riscv_vssubu_mu(m, src, a, b, N));
      else if constexpr (match(c, category::float_))                          return wide<T, N>(__riscv_vfsub_mu(m, src, a, b, N));
      else                                                                    return wide<T, N>(__riscv_vsub_mu(m, src, a, b, N));
    }
  }
}
