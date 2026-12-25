//================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/utility/overload/supports.hpp>
#include <eve/module/core/decorator/core.hpp>

EVE_NAMESPACE
{
  template<typename Options>
  struct abs_t : elementwise_callable<abs_t, Options, saturated_option>
  {
    template<eve::value T>
    EVE_ABI constexpr T operator()(T v) const noexcept
    { return EVE_DISPATCH_CALL(v); }

    EVE_CALLABLE_OBJECT(abs_t, abs_);
  };

//================================================================================================
//! @addtogroup eve_core_arithmetic
//! @{
//!   @var abs
//!   @brief `elementwise_callable` object computing the absolute value of the parameter.
//!
//!   @groupheader{Header file}
//!
//!   @code
//!   #include <eve/module/core.hpp>
//!   @endcode
//!
//!   @groupheader{Callable Signatures}
//!
//!   @code
//!   namespace eve
//!   {
//!      // Regular overload
//!      constexpr auto abs(value auto x)                          noexcept; // 1
//!
//!      // Lanes masking
//!      constexpr auto abs[conditional_expr auto c](value auto x) noexcept; // 2
//!      constexpr auto abs[logical_value auto m](value auto x)    noexcept; // 2
//!
//!      // Semantic options
//!      constexpr auto abs[saturated](value auto x)               noexcept; // 3
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x`: [value](@ref eve::value).
//!     * `c`: [Conditional expression](@ref eve::conditional_expr) masking the operation.
//!     * `m`: [Logical value](@ref eve::logical_value) masking the operation.
//!
//!   **Return value**
//!
//!   1. The absolute value of `x` if it is representable.
//!   2. [The operation is performed conditionally](@ref conditional).
//!   3. The saturated absolute value of `x`. More specifically, for signed
//!      integral, `abs[saturated](valmin(as<T>{}))` returns `eve::valmax(as<T>{}))`
//!
//!   @note The absolute value of `x` is always representable except for
//!    The minimum value of integral signed values. In that case, contrarily to the standard, the result is not
//!     undefined behaviour, but just incorrect. In this case, `eve::abs(valmin)` returns `valmin`.
//!
//!   @warning
//!   `abs` is also a standard library function name and there possibly exists a C macro version which may be called
//!    instead of the EVE version.<br/>
//!    To avoid confusion, use the `eve::abs` notation.
//!
//!  @groupheader{External references}
//!   *  [C++ standard reference](https://en.cppreference.com/w/cpp/numeric/math/abs)
//!   *  [Wolfram MathWorld](https://mathworld.wolfram.com/AbsoluteValue.html)
//!   *  [Wikipedia](https://en.wikipedia.org/wiki/Absolute_value)
//!
//!   @groupheader{Example}
//!   @godbolt{doc/core/abs.cpp}
//================================================================================================
  inline constexpr auto abs = functor<abs_t>;
//================================================================================================
//! @}
//================================================================================================
}

#include <eve/module/core/regular/impl/abs.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/regular/impl/simd/x86/abs.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/module/core/regular/impl/simd/ppc/abs.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/neon/abs.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/sve/abs.hpp>
#endif

#if defined(EVE_INCLUDE_WASM_HEADER)
#  include <eve/module/core/regular/impl/simd/wasm/abs.hpp>
#endif
