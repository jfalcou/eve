//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/concept/vectorized.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/traits/as_wide.hpp>
#include <eve/utility/overload.hpp>
#include <eve/utility/pattern.hpp>

EVE_NAMESPACE
{
template<typename Options>
struct basic_shuffle_t : callable<basic_shuffle_t, Options>
{
  template<simd_value V, shuffle_pattern Pattern>
  EVE_ABI constexpr as_wide_t<V, Pattern::size()> operator()(V v, Pattern p) const noexcept
  {
    return EVE_DISPATCH_CALL(v, p);
  }

  EVE_CALLABLE_OBJECT(basic_shuffle_t, basic_shuffle_);
};

inline constexpr auto basic_shuffle = functor<basic_shuffle_t>;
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
