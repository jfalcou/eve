//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch/wasm/tags.hpp>

EVE_NAMESPACE
{
  template<wasm_tag API> bool is_supported(API const&) noexcept
  {
#if defined(SPY_SIMD_IS_WASM)
    return true;
#else
    return false;
#endif
  }
}
