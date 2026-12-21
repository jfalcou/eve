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

//==================================================================================================
// Register count
//==================================================================================================

EVE_NAMESPACE
{
  struct register_count
  {
    static constexpr std::size_t general   = _::general_register_count;
    static constexpr std::size_t simd      = 32;
    static constexpr std::size_t predicate = 0;
  };
}

//==================================================================================================
// RVV SIMD ABI
//==================================================================================================
#include <riscv_vector.h>

#define EVE_CURRENT_ABI   ::eve::riscv_
#define EVE_CURRENT_API   ::eve::rvv_
