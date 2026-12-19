//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/implementation.hpp>
#include <cstring>

EVE_NAMESPACE::_
{
  template<relative_conditional_expr C, scalar_value T, width_type N, simd_compatible_ptr<wide<T, N>> Ptr>
  void store_impl(simd128_, C const& cx, wide<T, N> const& value, Ptr ptr) noexcept
    requires wasm_abi<abi_t<T, N>> && (!has_store_equivalent<wide<T, N>, Ptr>)
  {
    if      constexpr( !(C::is_complete && C::is_inverted) )    store_common(cpu_ {}, cx, value, ptr);
    else if constexpr( !std::is_pointer_v<Ptr> )                store(value, ptr.get());
    else if constexpr( N * sizeof(T) == wasm_128_::bytes )      wasm_v128_store(ptr, value);
    else                                                        std::memcpy(ptr, (T const*)(&value), N * sizeof(T));
  }
}
