//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/config.hpp>

#include <cstddef>

EVE_NAMESPACE
{
  namespace _
  {
#if defined(SPY_ARCH_IS_AMD64) && defined(__APX_F__)
    inline constexpr std::size_t general_register_count = 32;
#elif defined(SPY_ARCH_IS_AMD64)
    inline constexpr std::size_t general_register_count = 16;
#elif defined(SPY_ARCH_IS_X86)
    inline constexpr std::size_t general_register_count = 8;
#elif defined(SPY_ARCH_IS_ARM) && (defined(__aarch64__) || defined(_M_ARM64))
    inline constexpr std::size_t general_register_count = 31;
#elif defined(SPY_ARCH_IS_ARM)
    inline constexpr std::size_t general_register_count = 16;
#elif defined(SPY_ARCH_IS_PPC)
    inline constexpr std::size_t general_register_count = 32;
#elif defined(SPY_ARCH_IS_RISCV) && defined(__riscv_e)
    inline constexpr std::size_t general_register_count = 16;
#elif defined(SPY_ARCH_IS_RISCV)
    inline constexpr std::size_t general_register_count = 32;
#elif defined(SPY_ARCH_IS_WASM)
    inline constexpr std::size_t general_register_count = 16;
#else
    inline constexpr std::size_t general_register_count = 0;
#endif
  }
}
