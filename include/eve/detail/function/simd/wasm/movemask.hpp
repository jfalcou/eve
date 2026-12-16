//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/types/logical.hpp>
#include <cstdint>
#include <utility>

EVE_NAMESPACE::_
{
  template<arithmetic_scalar_value T, width_type N>
  std::pair<std::uint32_t, lanes_t<1>> movemask(logical<wide<T, N>> const& v) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    if      constexpr( sizeof(T) == 1 ) return {wasm_i8x16_bitmask(v), eve::lanes<1>};
    else if constexpr( sizeof(T) == 2 ) return {wasm_i16x8_bitmask(v), eve::lanes<1>};
    else if constexpr( sizeof(T) == 4 ) return {wasm_i32x4_bitmask(v), eve::lanes<1>};
    else                                return {wasm_i64x2_bitmask(v), eve::lanes<1>};
  }
}
