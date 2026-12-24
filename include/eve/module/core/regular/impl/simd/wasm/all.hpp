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
#include <eve/detail/remove_garbage.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, width_type N>
  auto all_(EVE_REQUIRES(simd128_), O const& opts, logical<wide<T, N>> v) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    if constexpr( O::contains(splat) )
      return logical<wide<T, N>> {all.behavior(current_api, opts.drop(splat), v)};
    else if constexpr( match_option<condition_key, O, ignore_none_>
                       && N * sizeof(T) == wasm_128_::bytes )
    {
      auto const m = v.bits();

      if      constexpr( sizeof(T) == 1 ) return wasm_i8x16_all_true(m);
      else if constexpr( sizeof(T) == 2 ) return wasm_i16x8_all_true(m);
      else if constexpr( sizeof(T) == 4 ) return wasm_i32x4_all_true(m);
      else                                return wasm_i64x2_all_true(m);
    }
    else
    {
      auto const mask = expand_mask_no_garbage(opts[condition_key], as(v)).bits();
      return !wasm_v128_any_true(wasm_v128_andnot(mask, v.bits()));
    }
  }
}
