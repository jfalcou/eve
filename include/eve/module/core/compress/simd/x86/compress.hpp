//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/compress/detail/compress_using_bmi.hpp>
#include <eve/module/core/compress/detail/compress_using_switch.hpp>

EVE_NAMESPACE::_
{
template<callable_options O, typename T, typename U, width_type N>
auto
compress_(EVE_REQUIRES(sse2_), O const& opts, wide<T, N> v, logical<wide<U, N>> mask) noexcept
requires(current_api < ssse3)
{
  return compress_using_switch[opts[condition_key]](v, mask);
}

template<callable_options O, typename T, typename U, width_type N>
auto
compress_(EVE_REQUIRES(avx2_), O const& opts, wide<T, N> v, logical<wide<U, N>> mask) noexcept
requires(N >= 4 && x86_supports_bmi_well)
{
  return compress_using_bmi(v, top_bits {mask, opts[condition_key]});
}
}
