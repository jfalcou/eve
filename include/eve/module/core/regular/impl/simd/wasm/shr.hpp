//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/abi.hpp>
#include <eve/detail/category.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/forward.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, integral_scalar_value T, width_type N, integral_scalar_value S>
  wide<T, N> shr_(EVE_REQUIRES(simd128_), O const&, wide<T, N> v, S s) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    constexpr auto c = categorize<wide<T, N>>();

    if      constexpr( c == category::int64x2  ) return wasm_i64x2_shr(v, s);
    else if constexpr( c == category::int32x4  ) return wasm_i32x4_shr(v, s);
    else if constexpr( c == category::int16x8  ) return wasm_i16x8_shr(v, s);
    else if constexpr( c == category::int8x16  ) return wasm_i8x16_shr(v, s);
    else if constexpr( c == category::uint64x2 ) return wasm_u64x2_shr(v, s);
    else if constexpr( c == category::uint32x4 ) return wasm_u32x4_shr(v, s);
    else if constexpr( c == category::uint16x8 ) return wasm_u16x8_shr(v, s);
    else if constexpr( c == category::uint8x16 ) return wasm_u8x16_shr(v, s);
  }
}
