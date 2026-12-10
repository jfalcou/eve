//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

// We successfully detected some native SIMD
#if defined(SPY_SIMD_IS_X86) && !defined(EVE_NO_SIMD)
#  define EVE_SUPPORTS_NATIVE_SIMD
#  define EVE_INCLUDE_X86_HEADER

// Don't trigger AVX512 if we don't have at least Skylake support
#  if defined(SPY_SIMD_IS_X86_AVX512)
#   if !(   defined(SPY_SIMD_IS_X86_AVX512_BW) && defined(SPY_SIMD_IS_X86_AVX512_CD)  \
        &&  defined(SPY_SIMD_IS_X86_AVX512_DQ) && defined(SPY_SIMD_IS_X86_AVX512_VL)  )
#    undef SPY_SIMD_IS_X86_AVX512
#    undef SPY_SIMD_DETECTED
#    define EVE_INCOMPLETE_AVX512_SUPPORT
#    define SPY_SIMD_IS_X86_AVX2
#    define SPY_SIMD_DETECTED ::spy::_::simd_version::avx2_
#   endif
#  endif

# if defined(EVE_INCOMPLETE_AVX512_SUPPORT) || \
     defined(SPY_SIMD_IS_X86_AVX512)        || \
     (defined(SPY_SIMD_IS_X86_AVX2) && defined(EVE_USE_BMI_ON_AVX2))
#define EVE_USE_BMI
#endif

#  if defined(SPY_SIMD_IS_X86_AVX512) && defined(EVE_AVX512_ENABLE_ZMM)
#    define EVE_AVX512_USE_ZMM
#  endif

#endif

#if defined(EVE_AVX512_DEFAULT_64_BYTES)
#  error "EVE_AVX512_DEFAULT_64_BYTES is replaced by EVE_AVX512_ENABLE_ZMM"
#  include "EVE_AVX512_DEFAULT_64_BYTES is replaced by EVE_AVX512_ENABLE_ZMM"
#endif

#if defined(EVE_AVX512_ENABLE_ZMM) && defined(EVE_AVX512_DISABLE_ZMM)
#  error "EVE_AVX512_ENABLE_ZMM and EVE_AVX512_DISABLE_ZMM cannot both be defined"
#  include "EVE_AVX512_ENABLE_ZMM and EVE_AVX512_DISABLE_ZMM cannot both be defined"
#endif

//==================================================================================================
//! @addtogroup eve_arch
//! @{
//!   @def EVE_AVX512_ENABLE_ZMM
//!   @brief Makes eve::wide use the 64-byte ZMM registers under AVX-512.
//!
//!   By default, **EVE** uses 32-byte registers under AVX-512, since some Intel processors lower
//!   their clock frequency after an instruction on a ZMM register, for the code that follows it as
//!   well. Defining the macro on the command line, or before the first **EVE** header, doubles
//!   eve::expected_width_v under AVX-512. It has no effect under other instruction sets.
//!
//!   **Example**
//!
//!   @code
//!   // Compiled with -march=skylake-avx512 -DEVE_AVX512_ENABLE_ZMM
//!   #include <eve/wide.hpp>
//!
//!   static_assert(eve::wide<float>::size() == 16);
//!   @endcode
//!
//!   @see EVE_AVX512_DISABLE_ZMM
//!
//!   @def EVE_AVX512_DISABLE_ZMM
//!   @brief Keeps eve::wide in 32-byte registers under AVX-512, which is the default.
//!
//!   Defining it together with EVE_AVX512_ENABLE_ZMM is an error.
//!
//!   @see EVE_AVX512_ENABLE_ZMM
//! @}
//==================================================================================================
#if defined(EVE_DOXYGEN_INVOKED)
#  define EVE_AVX512_ENABLE_ZMM
#  define EVE_AVX512_DISABLE_ZMM
#endif
