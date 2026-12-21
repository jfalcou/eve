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
#include <eve/module/core/constant/true.hpp>
#include <eve/detail/remove_garbage.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, width_type N>
   auto any_(EVE_REQUIRES(vmx_), O const& opts, logical<wide<T, N>> v) noexcept
    requires ppc_abi<abi_t<T, N>>
  {
    auto m = v.bits();

    if constexpr (O::contains(splat)) return logical<wide<T, N>> { any.behavior(current_api, opts.drop(splat), v) };
    else if constexpr( sizeof(T) == 8 && !(current_api >= vsx_2_07) )
      return any.behavior(cpu_ {}, opts, v);
    else if constexpr (N == 1)
    {
      if constexpr (match_option<condition_key, O, ignore_none_>)
      {
        return static_cast<bool>(m.get(0));
      }
      else
      {
        const auto cm = expand_mask(opts[condition_key], as(v));
        return static_cast<bool>(m.get(0)) && static_cast<bool>(cm.get(0));
      }
    }
    else
    {
      if constexpr (match_option<condition_key, O, ignore_none_>)
      {
        m = remove_garbage(m);
      }
      else
      {
        m &= expand_mask_no_garbage(opts[condition_key], as(v)).bits();
      }

      return static_cast<bool>(vec_any_eq(m.storage(), true_(as<logical<wide<T>>>{}).storage()));
    }
  }
}

