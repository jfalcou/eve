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
template<typename Options>
struct shuffle_l2_t : callable<shuffle_l2_t, Options>
{
  template<typename... Args>
  EVE_ABI auto operator()(Args... args) const noexcept
  {
    return EVE_DISPATCH_CALL_NT(args...);
  }

  EVE_CALLABLE_OBJECT(shuffle_l2_t, shuffle_l2_);
};

inline constexpr auto shuffle_l2 = functor<shuffle_l2_t>;
}

#include <eve/detail/shuffle_v2/simd/common/shuffle_l2.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/detail/shuffle_v2/simd/x86/shuffle_l2.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/detail/shuffle_v2/simd/arm/neon/shuffle_l2.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/detail/shuffle_v2/simd/arm/sve/shuffle_l2.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/detail/shuffle_v2/simd/ppc/shuffle_l2.hpp>
#endif

#if defined(EVE_INCLUDE_WASM_HEADER)
#  include <eve/detail/shuffle_v2/simd/wasm/shuffle_l2.hpp>
#endif
