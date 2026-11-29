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

// level4 and level5 combine up to 2 instructions

template<typename Options>
struct shuffle_l4_l5_t : callable<shuffle_l4_l5_t, Options>
{
  EVE_CALLABLE_OBJECT(shuffle_l4_l5_t, shuffle_l4_l5_);

  template<typename... Args>
  EVE_ABI auto operator()(Args... args) const noexcept
    requires requires { deferred_call(eve::current_api, this->options(), args...); }
  {
    return EVE_DISPATCH_CALL_NT(args...);
  }
};

inline constexpr auto shuffle_l4_l5 = functor<shuffle_l4_l5_t>;
}

#include <eve/detail/shuffle_v2/simd/common/shuffle_l4_l5.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/detail/shuffle_v2/simd/x86/shuffle_l4_l5.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/detail/shuffle_v2/simd/arm/neon/shuffle_l4_l5.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/detail/shuffle_v2/simd/arm/sve/shuffle_l4_l5.hpp>
#endif
