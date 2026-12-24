//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch/cpu/register_count.hpp>
#include <eve/config.hpp>
#include <cstddef>

EVE_NAMESPACE
{
  struct register_count
  {
    static constexpr std::size_t general   = _::general_register_count;
    static constexpr std::size_t simd      = 16;
    static constexpr std::size_t predicate = 0;
  };
}

#include <wasm_simd128.h>

#define EVE_CURRENT_ABI ::eve::wasm_128_
#define EVE_CURRENT_API ::eve::simd128_
