//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/shuffle_v2/shuffle_v2_fwd.hpp>

#include <eve/utility/overload.hpp>

EVE_NAMESPACE
{
template<typename Options>
struct shuffle_l_fallback_t : callable<shuffle_l_fallback_t, Options>
{
  EVE_CALLABLE_OBJECT(shuffle_l_fallback_t, shuffle_l_fallback_);

  template<typename... Args>
  EVE_ABI auto operator()(Args... args) const noexcept
    requires requires { deferred_call(eve::current_api, this->options(), args...); }
  {
    return EVE_DISPATCH_CALL_NT(args...);
  }
};

inline constexpr auto shuffle_l_fallback = functor<shuffle_l_fallback_t>;
}

#include <eve/detail/shuffle_v2/simd/common/shuffle_l_fallback.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/detail/shuffle_v2/simd/x86/shuffle_l_fallback.hpp>
#endif
