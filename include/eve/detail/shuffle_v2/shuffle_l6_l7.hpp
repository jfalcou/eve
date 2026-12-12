//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/shuffle_v2/native_shuffle_helpers.hpp>

#include <eve/utility/overload.hpp>

EVE_NAMESPACE
{

// level6 and level7 combine up to 3 instructions

template<typename Options>
struct shuffle_l6_l7_t : callable<shuffle_l6_l7_t, Options>
{
  EVE_CALLABLE_OBJECT(shuffle_l6_l7_t, shuffle_l6_l7_);

  template<typename... Args>
  EVE_ABI auto operator()(Args... args) const noexcept
    requires requires { deferred_call(eve::current_api, this->options(), args...); }
  {
    return EVE_DISPATCH_CALL_NT(args...);
  }
};

inline constexpr auto shuffle_l6_l7 = functor<shuffle_l6_l7_t>;
}

#include <eve/detail/shuffle_v2/simd/common/shuffle_l6_l7.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/detail/shuffle_v2/simd/x86/shuffle_l6_l7.hpp>
#endif
