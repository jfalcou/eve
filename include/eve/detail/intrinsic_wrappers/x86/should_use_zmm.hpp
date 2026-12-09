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

EVE_NAMESPACE::_
{
  template<simd_value... Ts>
  inline constexpr bool should_use_zmm = current_api >= avx512 && x86_isa_::avx512_use_zmm;
}
