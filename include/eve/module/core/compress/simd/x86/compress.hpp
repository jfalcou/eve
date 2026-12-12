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
template<relative_conditional_expr C, typename T, typename U, width_type N>
auto
compress_(EVE_SUPPORTS(sse2_), C c, wide<T, N> v, logical<wide<U, N>> mask) noexcept
requires(current_api < ssse3)
{
  static_assert(!eve::product_type<T>, "eve::compress does not support product types, compress each field separately");
  if constexpr( C::is_complete && !C::is_inverted ) return compress_(EVE_RETARGET(cpu_), c, v, mask);
  return compress_using_switch[c](v, mask);
}

template<relative_conditional_expr C, typename T, typename U, width_type N>
auto
compress_(EVE_SUPPORTS(avx2_), C c, wide<T, N> v, logical<wide<U, N>> mask) noexcept
requires(N >= 4 && eve::current_abi_type::supports_bmi_well && !compress_has_native<T, N>())
{
  static_assert(!eve::product_type<T>, "eve::compress does not support product types, compress each field separately");
  if constexpr( C::is_complete && !C::is_inverted ) return compress_(EVE_RETARGET(cpu_), c, v, mask);
  else return compress_using_bmi(v, top_bits {mask, c});
}
}
