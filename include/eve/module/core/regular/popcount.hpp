//======================================================================================================================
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
#include <eve/detail/assert_utils.hpp>

EVE_NAMESPACE
{
  template<typename Options>
  struct popcount_t : elementwise_callable<popcount_t, Options>
  {
    template<unsigned_value T>
    EVE_ABI constexpr T operator()(T t) const noexcept
    {
      return EVE_DISPATCH_CALL(t);
    }

    EVE_CALLABLE_OBJECT(popcount_t, popcount_);
  };

//================================================================================================
//! @addtogroup eve_core_bitops
//! @{
//!   @var popcount
//!   @brief `elementwise_callable` object computing elementwise the number of bits set in the parameter.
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
//!      constexpr auto popcount(unsigned_value auto x) noexcept;
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x`: [unsigned argument](@ref eve::unsigned_value).
//!
//!    **Return value**
//!
//!    The value of  number of bits set in the value `x` is returned.
//!
//!  @groupheader{Example}
//!  @godbolt{doc/core/popcount.cpp}
//================================================================================================
  inline constexpr auto popcount = functor<popcount_t>;
//================================================================================================
//! @}
//================================================================================================

}

#include <eve/module/core/regular/impl/popcount.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/regular/impl/simd/x86/popcount.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/sve/popcount.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/neon/popcount.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/module/core/regular/impl/simd/ppc/popcount.hpp>
#endif

#if defined(EVE_INCLUDE_WASM_HEADER)
#  include <eve/module/core/regular/impl/simd/wasm/popcount.hpp>
#endif
