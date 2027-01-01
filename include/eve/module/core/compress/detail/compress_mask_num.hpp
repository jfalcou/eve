//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/detail/implementation.hpp>

// compress_store_swizzle_mask_num
//
// For the explanation see compress_using_masks.hpp
//
// Returns {num, count}, for 16 elements - twice, for both halves.
// Only the 4 elements version accepts ignore.

EVE_NAMESPACE
{
  EVE_REGISTER_CALLABLE(compress_store_swizzle_mask_num_)
  EVE_DECLARE_CALLABLE(compress_store_swizzle_mask_num_, compress_store_swizzle_mask_num)

  namespace _
  {
    EVE_ALIAS_CALLABLE(compress_store_swizzle_mask_num_, compress_store_swizzle_mask_num);
  }

  EVE_CALLABLE_API(compress_store_swizzle_mask_num_, compress_store_swizzle_mask_num)
}

#include <eve/module/core/compress/detail/simd/common/compress_mask_num.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/compress/detail/simd/x86/compress_mask_num.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/module/core/compress/detail/simd/arm/neon/compress_mask_num.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/module/core/compress/detail/simd/ppc/compress_mask_num.hpp>
#endif
