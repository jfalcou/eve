//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/utility/as_element.hpp>
#include <eve/concept/value.hpp>
#include <eve/detail/abi.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/module/core/detail/generic/lookup_helpers.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, typename I, width_type N>
  wide<T, N> lookup_(EVE_REQUIRES(simd128_), O const&, wide<T, N> a, wide<I, N> idx) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    using i_t = wide<as_integer_t<T, unsigned>, N>;

    if      constexpr( sizeof(T) != sizeof(I) ) return lookup(a, convert(idx, as_element<i_t> {}));
    else if constexpr( sizeof(T) == 1 )         return wasm_i8x16_swizzle(a, idx);
    else
    {
      wide<std::uint8_t, 16> const bytes {repeater<T, I>};
      i_t const                    first = wasm_i8x16_swizzle(idx << shift<T>, bytes);
      return wasm_i8x16_swizzle(a, first + i_t {offset<T>});
    }
  }
}
