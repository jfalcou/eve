//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once
#include <eve/conditional.hpp>
EVE_NAMESPACE::_
{

template<callable_options O, typename T, width_type N, typename U>
auto
compress_(EVE_REQUIRES(rvv_), O const& opts, wide<T, N> v, logical<wide<U, N>> mask) noexcept
requires rvv_abi<abi_t<T, N>>
{
  auto                c_mask        = expand_mask(opts[condition_key], as<wide<T, N>> {});
  auto                formated_mask = simd_cast(mask, as<logical<wide<T, N>>> {});
  logical<wide<T, N>> real_mask     = __riscv_vmand(c_mask, formated_mask, N);
  wide<T, N>          init {0};
  wide<T, N>          compressed      = __riscv_vcompress_tu(init, v, real_mask, N);
  auto                new_element_num = count_true(real_mask);
  kumi::tuple         cur {compressed, new_element_num};
  return kumi::array {cur};
}

template<callable_options O, typename T, width_type N, typename U>
auto
compress_(EVE_REQUIRES(rvv_), O const& opts, wide<T, N> v, logical<wide<U, N>> mask) noexcept
requires aggregated_abi<abi_t<T, N>>
{
  auto [l, h]   = v.slice();
  auto [ml, mh] = (mask && opts[condition_key].mask(as(mask))).slice();
  return kumi::cat(compress(l, ml), compress(h, mh));
}
}
