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
  auto any_(EVE_REQUIRES(simd128_), O const& opts, logical<wide<T, N>> v) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    if constexpr( O::contains(splat) )
      return logical<wide<T, N>> {any.behavior(current_api, opts.drop(splat), v)};
    else
    {
      auto m = v.bits();

      if constexpr( match_option<condition_key, O, ignore_none_> ) m = remove_garbage(m);
      else m &= expand_mask_no_garbage(opts[condition_key], as(v)).bits();

      return wasm_v128_any_true(m);
    }
  }
}
