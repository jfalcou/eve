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

EVE_NAMESPACE
{
template<typename Options>
struct compress_copy_scalar_impl_t : callable<compress_copy_scalar_impl_t, Options>
{
  template<typename Settings, typename I, typename L, typename O>
  EVE_ABI auto operator()(Settings settings, I f, L m, O o) const noexcept
  {
    return EVE_DISPATCH_CALL_NT(settings, f, m, o);
  }

  EVE_CALLABLE_OBJECT(compress_copy_scalar_impl_t, compress_copy_scalar_impl_);
};

inline constexpr auto compress_copy_scalar_impl = functor<compress_copy_scalar_impl_t>;
}

//================================================================================================
//! @addtogroup eve_core_compress
//! @{
//!    @var compress_copy_scalar
//!    @brief One of the implementations for eve::compress_copy that relies on
//!    only scalar reads/writes
//!
//!   **Defined in Header**
//!
//!   @code
//!   #include <eve/module/core.hpp>
//!   @endcode
//!
//!   @warning you should probably use eve::compress_copy.
//!
//!   eve::compress_copy will either call this or eve::compress_copy_simd.
//!   We believe eve::compress_copy makes correct selection of which one to use
//!   but this is exposed in case we didn't.
//!
//!   Api completely matches eve::compress_copy.
//!
//!   @groupheader{Callable Signatures}
//!
//!   @code
//!   namespace eve
//!   {
//!
//!      template <relative_conditional_expr C1,
//!                relative_conditional_expr C2,
//!                typename I,
//!                logical_simd_value L,
//!                typename O>
//!      auto compress_copy_scalar
//!        [safe/unsafe][sparse/dense]
//!        [C1 ignore_in][C2 ignore_out](
//!           I in,
//!           L mask,
//!           O out) -> unaligned_t<O>;   // (1)
//!
//!      template <relative_conditional_expr C1,
//!                relative_conditional_expr C2,
//!                typename I,
//!                logical_simd_value L,
//!                typename O>
//!      auto compress_copy_scalar
//!        [safe/unsafe][sparse/dense]
//!        [C1 ignore_in][C2 ignore_out](
//!           I in,
//!           wide<value_type_t<I>, L::size()> preloaded,
//!           L mask,
//!           O out) -> unaligned_t<O>;   // (2)
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!   @see eve::compress_copy
//!
//!   **Return value**
//!
//!   @see eve::compress_copy
//================================================================================================

#include <eve/module/core/compress/simd/common/compress_copy_scalar.hpp>
  //================================================================================================
  //!  @}
  //================================================================================================

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/module/core/compress/simd/arm/sve/compress_copy_scalar.hpp>
#endif
