//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/concept/vectorized.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/utility/overload.hpp>

// compress_using_switch
//
// This is an implementation of `compress` for sse2 only.

EVE_NAMESPACE
{
  template<typename Options>
  struct compress_using_switch_t : callable<compress_using_switch_t, Options>
  {
    template<typename C, simd_value V, simd_value L>
    EVE_ABI auto operator()(C c, V v, L mask) const noexcept { return EVE_DISPATCH_CALL_NT(c, v, mask); }

    EVE_CALLABLE_OBJECT(compress_using_switch_t, compress_using_switch_);
  };

  inline constexpr auto compress_using_switch = functor<compress_using_switch_t>;
}

#include <eve/module/core/compress/detail/simd/common/compress_using_switch.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/compress/detail/simd/x86/compress_using_switch.hpp>
#endif
