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
#include <eve/traits/element_type.hpp>
#include <eve/traits/max_scalar_size.hpp>
#include <eve/traits/width.hpp>

#include <cstdint>

EVE_NAMESPACE::_
{
  // We only use 64 byte registers if:
  // a) they are globally enabled with a flag.
  // b) they have been used already.
  template<simd_value... Ts>
  inline constexpr bool should_use_zmm =
       current_api >= avx512
    && (   expected_width_v<std::uint8_t> == 64
        || ((max_scalar_size_v<element_type_t<Ts>> * width_v<Ts> >= 64) || ...));
}
