//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/utility/as.hpp>
#include <eve/concept/value.hpp>
#include <eve/detail/apply_over.hpp>
#include <eve/config.hpp>
#include <eve/traits.hpp>
#include <bit>

EVE_NAMESPACE::_
{
  template<typename T, callable_options O>
   constexpr auto popcount_(EVE_REQUIRES(cpu_), O const&, T x) noexcept
  {
    if constexpr( scalar_value<T> ) return T(std::popcount(x));
    else                            return map(popcount,x);
  }
}
