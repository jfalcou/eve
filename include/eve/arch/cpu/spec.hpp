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

#if !defined(EVE_CURRENT_ABI)
#  define EVE_CURRENT_ABI ::eve::emulated_
#  define EVE_CURRENT_API ::eve::undefined_simd_

EVE_NAMESPACE
{
  struct register_count
  {
    static constexpr std::size_t general   = _::general_register_count;
    static constexpr std::size_t simd      = 0;
    static constexpr std::size_t predicate = 0;
  };
}
#endif
