//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/utility/conditional.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/detail/remove_garbage.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, typename T, width_type N>
   auto minimum_(EVE_REQUIRES(sve_), O const& opts, wide<T, N> v) noexcept
    requires sve_abi<abi_t<T, N>>
  {
    if constexpr (O::contains(splat))
    {
      // Attempts to force the use of a broadcasting mov
      return wide<T, N>{ wide<T>{ minimum[opts.drop(splat)].retarget(current_api, v) } };
    }
    else
    {
      // svminv is expensive on some architectures.
      // The scalar approach should be faster for <=2 lanes on Neoverse at least up to V3.
      if constexpr (match_option<condition_key, O, ignore_none_> && (N <= 2))
      {
        return eve::_::apply<N>([&](auto... I)
        {
          return eve::min(v.get(I)...);
        });
      }
      else
      {
        auto m = expand_mask_no_garbage(opts[condition_key], as<logical<wide<T, N>>>{});
        return svminv(m, v);
      }
    }
  }
}
