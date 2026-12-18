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
compress_(EVE_REQUIRES(sse2_), O const& o, wide<T, N> v, logical<wide<U, N>> mask) noexcept
requires(current_api < ssse3)
{
  using C = rbr::result::fetch_t<condition_key, O>;
  auto c  = o[condition_key];

  if constexpr( C::is_complete && !C::is_inverted ) return compress.behavior(cpu_{}, o, v, mask);
  return compress_using_switch(c, v, mask);
}

template<callable_options O, typename T, typename U, width_type N>
auto
compress_(EVE_REQUIRES(avx2_), O const& o, wide<T, N> v, logical<wide<U, N>> mask) noexcept
requires(N >= 4 && eve::current_abi_type::supports_bmi_well)
{
  using C = rbr::result::fetch_t<condition_key, O>;
  auto c  = o[condition_key];

  if constexpr( C::is_complete && !C::is_inverted ) return compress.behavior(cpu_{}, o, v, mask);
  else return compress_using_bmi(v, top_bits {mask, c});
}
}
