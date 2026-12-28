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

EVE_NAMESPACE::_
{
template<relative_conditional_expr C, scalar_value T, width_type N, simd_compatible_ptr<wide<T, N>> Ptr>
 void store_impl(vsx_, C const& cx, wide<T, N> const& value, Ptr ptr) noexcept
  requires ppc_abi<abi_t<T, N>> && (!has_store_equivalent<wide<T, N>, Ptr>)
{
  if constexpr (!(C::is_complete && C::is_inverted))
  {
    store_common(cpu_{}, cx, value, ptr);
  }
  else if constexpr( !std::is_pointer_v<Ptr> )
  {
    store(value, ptr.get());
  }
  else if constexpr( N * sizeof(T) == ppc_::bytes )
  {
    // 64bits integrals are not supported by vec_vsx_st on some compilers
    if constexpr( sizeof(T) == 8 && std::is_integral_v<T> )
    {
      vec_vsx_st((__vector double)(value.storage()), 0, (double *)(ptr));
    }
    else { vec_vsx_st(value.storage(), 0, ptr); }
  }
  else memcpy(ptr, (T const *)(&value), N * sizeof(T));
}
}
