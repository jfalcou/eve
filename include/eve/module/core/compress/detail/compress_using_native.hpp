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

// compress_using_native
//
// Implementation of compress for platforms with a hardware compress instruction:
// vpcompress (avx512), svcompact (sve), vcompress (rvv).
EVE_NAMESPACE
{
  EVE_REGISTER_CALLABLE(compress_using_native_)
  EVE_DECLARE_CALLABLE(compress_using_native_, compress_using_native)

  namespace _
  {
    EVE_ALIAS_CALLABLE(compress_using_native_, compress_using_native);
  }

  EVE_CALLABLE_API(compress_using_native_, compress_using_native)
}

EVE_NAMESPACE::_
{
  template<typename T, width_type N> constexpr bool compress_has_native()
  {
         if constexpr( current_api >= avx512 || current_api >= sve ) return true;
    else if constexpr( current_api >= rvv )                          return rvv_abi<abi_t<T, N>>;
    else                                                             return false;
  }
}

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/compress/detail/simd/x86/compress_using_native.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/module/core/compress/detail/simd/arm/sve/compress_using_native.hpp>
#endif

#if defined(EVE_INCLUDE_RISCV_HEADER)
#  include <eve/module/core/compress/detail/simd/riscv/compress_using_native.hpp>
#endif
