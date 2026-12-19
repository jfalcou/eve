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

EVE_NAMESPACE
{
EVE_REGISTER_CALLABLE(basic_shuffle_)
EVE_DECLARE_CALLABLE(basic_shuffle_, basic_shuffle)

namespace _
{
  EVE_ALIAS_CALLABLE(basic_shuffle_, basic_shuffle);
}

EVE_CALLABLE_API(basic_shuffle_, basic_shuffle)
}

#include <eve/module/core/detail/generic/basic_shuffle.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/detail/simd/x86/basic_shuffle.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/module/core/detail/simd/ppc/basic_shuffle.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/module/core/detail/simd/arm/neon/basic_shuffle.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/module/core/detail/simd/arm/sve/basic_shuffle.hpp>
#endif

#if defined(EVE_INCLUDE_WASM_HEADER)
#  include <eve/module/core/detail/simd/wasm/basic_shuffle.hpp>
#endif
