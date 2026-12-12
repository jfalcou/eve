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

// Based on: https://stackoverflow.com/a/36951611/5021064
// Explanation (a bit outdated): https://stackoverflow.com/a/61431303/5021064
// Mask functions return the compressed indexes and the popcount.
//
// Credit for the idea goes to @PeterCordes

EVE_NAMESPACE
{
  template<typename Options>
  struct compress_using_bmi_t : callable<compress_using_bmi_t, Options>
  {
    template<simd_value V, typename L>
    EVE_ABI auto operator()(V v, L mask) const noexcept { return EVE_DISPATCH_CALL_NT(v, mask); }

    EVE_CALLABLE_OBJECT(compress_using_bmi_t, compress_using_bmi_);
  };

  inline constexpr auto compress_using_bmi = functor<compress_using_bmi_t>;
}

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/compress/detail/simd/x86/compress_using_bmi.hpp>
#endif
