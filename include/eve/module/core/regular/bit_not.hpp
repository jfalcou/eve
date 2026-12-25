//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/utility/overload.hpp>
#include <eve/module/core/decorator/core.hpp>
#include <eve/forward.hpp>
#include <eve/module/core/regular/bit_cast.hpp>
#include <eve/module/core/regular/bit_xor.hpp>
#include <eve/module/core/constant/allbits.hpp>

EVE_NAMESPACE
{

  template<typename Options>
  struct bit_not_t : bit_callable<bit_not_t, Options>
  {
    template<eve::value T>
    EVE_ABI constexpr T operator()(T v) const noexcept
    { return EVE_DISPATCH_CALL(v); }

    EVE_CALLABLE_OBJECT(bit_not_t, bit_not_);
  };

//================================================================================================
//! @addtogroup eve_core_bitops
//! @{
//!   @var bit_not
//!   @brief  `elementwise_callable` object computing the one complement of the parameter.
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
//!      constexpr auto bit_not(value auto x)                          noexcept; // 1
//!
//!      // Lanes masking
//!      constexpr auto bit_not[conditional_expr auto c](value auto x) noexcept; // 2
//!      constexpr auto bit_not[logical_value auto m](value auto x)    noexcept; // 2
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x`: [argument](@ref eve::value).
//!     * `c`: [Conditional expression](@ref eve::conditional_expr) masking the operation.
//!     * `m`: [Logical value](@ref eve::logical_value) masking the operation.
//!
//!    **Return value**
//!
//!      1. The value of the bitwise NOT of the parameter is returned.
//!      2. [The operation is performed conditionally](@ref conditional).
//!
//!  @groupheader{Example}
//!  @godbolt{doc/core/bit_not.cpp}
//================================================================================================
  inline constexpr auto bit_not = functor<bit_not_t>;
//================================================================================================
//! @}
//================================================================================================

  namespace _
  {
    template<value T, callable_options O>
    constexpr T bit_not_(EVE_REQUIRES(cpu_), O const&, T const& v) noexcept
    {
      return bit_xor(v, allbits(eve::as(v)));
    }
  }
}

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/module/core/regular/impl/simd/ppc/bit_not.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/neon/bit_not.hpp>
#endif

#if defined(EVE_INCLUDE_WASM_HEADER)
#  include <eve/module/core/regular/impl/simd/wasm/bit_not.hpp>
#endif
