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
  auto add_(EVE_REQUIRES(rvv_), O const& opts, wide<T, N> a, wide<T, N> b) noexcept
  requires (rvv_abi<abi_t<T, N>> && !O::contains(mod))
  {
    constexpr auto c = categorize<wide<T, N>>();

    if constexpr (match(c, category::float16) && !_::supports_fp16_vector_ops && !O::contains(widen))
    {
      if constexpr (O::contains_any(lower, upper, to_nearest_odd)) return _::map(add[opts], a, b);
      else                                                         return apply_fp16_as_fp32(add[opts], a, b);
    }
    else if constexpr (O::contains(widen))
    {
      using w_t = upgrade_t<wide<T, N>>;

      if constexpr (  sizeof(T) == 8 || O::contains_any(saturated, lower, upper, to_nearest_odd)
                   || (match(c, category::float16) && !_::supports_fp16_vector_ops))
      {
        return add.behavior(cpu_{}, opts, a, b);
      }
      else if constexpr (!rvv_abi<typename w_t::abi_type>)
      {
        auto [al, ah] = a.slice();
        auto [bl, bh] = b.slice();
        return w_t(add[opts](al, bl), add[opts](ah, bh));
      }
      else if constexpr (match(c, category::float_)) return w_t(__riscv_vfwadd_vv(a, b, N));
      else if constexpr (match(c, category::int_))   return w_t(__riscv_vwadd_vv(a, b, N));
      else                                           return w_t(__riscv_vwaddu_vv(a, b, N));
    }
    else if constexpr (O::contains(to_nearest_odd) && floating_value<T>)
    {
      return add.behavior(cpu_{}, opts, a, b);
    }
    else if constexpr (O::contains_any(lower, upper) && floating_value<T>)
    {
      if constexpr (O::contains(strict)) return add.behavior(cpu_{}, opts, a, b);
      else
      {
        constexpr auto frm = O::contains(lower) ? __RISCV_FRM_RDN : __RISCV_FRM_RUP;
        return wide<T, N>(__riscv_vfadd(a, b, frm, N));
      }
    }
    else if constexpr (O::contains(saturated) && match(c, category::int_))  return wide<T, N>(__riscv_vsadd(a, b, N));
    else if constexpr (O::contains(saturated) && match(c, category::uint_)) return wide<T, N>(__riscv_vsaddu(a, b, N));
    else if constexpr (match(c, category::float_))                          return wide<T, N>(__riscv_vfadd(a, b, N));
    else                                                                    return wide<T, N>(__riscv_vadd(a, b, N));
  }

  template<callable_options O, conditional_expr C, arithmetic_scalar_value T, width_type N>
  auto add_(EVE_REQUIRES(rvv_), C const& cx, O const& opts, wide<T, N> a, wide<T, N> b) noexcept
  requires (rvv_abi<abi_t<T, N>> && !O::contains(mod))
  {
    constexpr auto c = categorize<wide<T, N>>();

    if constexpr (O::contains(widen)) return add[opts][cx].retarget(cpu_{}, a, b);
    else if constexpr (C::is_complete) return alternative(cx, a, as(a));
    else if constexpr (  (O::contains_any(strict, to_nearest_odd) && floating_value<T>)
                      || (match(c, category::float16) && !_::supports_fp16_vector_ops))
    {
      return add[opts][cx].retarget(cpu_{}, a, b);
    }
    else
    {
      wide<T, N> src = alternative(cx, a, as(a));
      auto       m   = cx.mask(as(a));

      if constexpr (O::contains_any(lower, upper) && floating_value<T>)
      {
        constexpr auto frm = O::contains(lower) ? __RISCV_FRM_RDN : __RISCV_FRM_RUP;
        return wide<T, N>(__riscv_vfadd_mu(m, src, a, b, frm, N));
      }
      else if constexpr (O::contains(saturated) && match(c, category::int_))  return wide<T, N>(__riscv_vsadd_mu(m, src, a, b, N));
      else if constexpr (O::contains(saturated) && match(c, category::uint_)) return wide<T, N>(__riscv_vsaddu_mu(m, src, a, b, N));
      else if constexpr (match(c, category::float_))                          return wide<T, N>(__riscv_vfadd_mu(m, src, a, b, N));
      else                                                                    return wide<T, N>(__riscv_vadd_mu(m, src, a, b, N));
    }
  }
}
