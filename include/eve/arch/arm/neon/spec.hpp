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
  static constexpr std::size_t general = _::general_register_count;

#if defined(__aarch64__) || defined(_M_ARM64)
  static constexpr std::size_t simd = 32;
#else
  static constexpr std::size_t simd = 16;
#endif

#if defined(__ARM_FEATURE_SVE)
  static constexpr std::size_t predicate = 16;
#else
  static constexpr std::size_t predicate = 0;
#endif
};
}

//==================================================================================================
// NEON SIMD ABI
//==================================================================================================
#include <arm_neon.h>

#if defined(EVE_SIMD_IS_ARM_ASIMD)
#  define EVE_CURRENT_ABI   ::eve::arm_128_
#  define EVE_CURRENT_API   ::eve::asimd_
#elif defined(EVE_SIMD_IS_ARM_NEON)
#  define EVE_CURRENT_ABI   ::eve::arm_128_
#  define EVE_CURRENT_API   ::eve::neon128_
#endif

