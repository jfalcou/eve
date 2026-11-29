//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/config.hpp>
#include <eve/arch/width.hpp>


EVE_PLATFORM_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_arch
  //! @{
  //!   @namespace platform
  //!   @brief  Platform specific constexpr information
  //!
  //!   Provides constexpr information about the status (supported or not) of various platform
  //!   computing capability. Some of those information are tied to the current target architecture,
  //!   some from compiler options, and some from explicit preprocessor options.
  //! @}
  //================================================================================================
  //! @brief Indicates if current platform supports hardware fuse multiply add 
  //! If this value evaluates to `true`, implementation of functions will use FMAs the same
  //! way on vector or scalar inputs in order to avoid rounding differently.
#if defined(EVE_HAS_HARDWARE_FMA)
  inline constexpr bool supports_hardware_fma = true;
#else
  inline constexpr bool supports_hardware_fma = false;
#endif

  //! @brief Indicates if current platform supports simd operations
  //! If this value evaluates to `false`, implementation of functions will emulate simd operations using arrays.    
  //! By default, it evaluates to `true`. This can be changed by using `-DEVE_NO_SIMD`.
# if defined(EVE_NO_SIMD)
  inline constexpr bool supports_simd = false;
# else
  inline constexpr bool supports_simd = true;
#endif

  inline constexpr std::ptrdiff_t min_page_size =
    ((spy::operating_system == spy::macos_ || spy::operating_system == spy::ios_) &&
     spy::architecture == spy::arm_) ? 16384 : 4096;

  //! @brief Indicates the size in bytes of the current platform cache line
  //! The returned value is 128 on arm platforms running macOS or iOS, and 64 elsewhere.
  inline constexpr std::ptrdiff_t cache_line_size =
    ((spy::operating_system == spy::macos_ || spy::operating_system == spy::ios_) &&
     spy::architecture == spy::arm_) ? 128 : 64;

  //! @brief Indicates if current platform supports NaN values
  //! If this value evaluates to `true`, implementation of functions will not take any special
  //! provision to handle NaN input.
  //! By default, it evaluates to `true`. This can be changed by using -ffast-math
  //! or `-DEVE_NO_NANS`.
#if defined(EVE_NO_NANS)
  inline constexpr bool supports_nans = false;
#else
  inline constexpr bool supports_nans = true;
#endif

  //! @brief Indicates if current platform supports infinites values
  //! If this value evaluates to `true`, implementation of functions will not take any special
  //! provision to handle infinites input.
  //! By default, it evaluates to `true`. This can be changed by using -ffast-math
  //! or `-DEVE_NO_INFINITIES`.
#if defined(EVE_NO_INFINITIES)
  inline constexpr bool supports_infinites = false;
#else
  inline constexpr bool supports_infinites = true;
#endif

  //! @brief Indicates if current platform supports invalids values
  //! If this value evaluates to `true`, implementation of functions will not take any special
  //! provision to handle neither NaN nor infinites input.
  //! By default, it evaluates to `true`. This can be changed by using -ffast-math
  //! , `-DEVE_NO_INFINITIES -DEVE_NO_NANS` or directly`-DEVE_NO_INVALIDS`.
  inline constexpr bool supports_invalids = supports_infinites && supports_nans;

  //! @brief Indicates if current platform supports negative 0
  //! If this value evaluates to `true`, implementation of functions will not take any special
  //! provision to handle negative 0 input.
  //! By default, it evaluates to `true`. This can be changed by using -ffast-math
  //! or `-DEVE_NO_MINUSZERO`.
#if defined(EVE_NO_MINUSZERO)
  inline constexpr bool supports_negative_zero = false;
#else
  inline constexpr bool supports_negative_zero = true;
#endif

  //! @brief Indicates if current platform supports denormal values
  //! If this value evaluates to `true`, implementation of functions will not take any special
  //! provision to handle denormal values input.
  //! By default, it evaluates to `true`. This can be changed by using -ffast-math
  //! or `-DEVE_NO_DENORMALS`.
#if defined(EVE_NO_DENORMALS)
  inline constexpr bool supports_denormals = false;
#else
  inline constexpr bool supports_denormals  = true;
#endif
}

EVE_NAMESPACE::_
{
  //================================================================================================
  // Number of lanes of type `T` that fit in a single cache line
  //================================================================================================
  template<typename T>
  constexpr width_type cache_line_width = eve::platform::cache_line_size / sizeof(T);
}
