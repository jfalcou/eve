//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/traits/as_integer.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/detail/intrinsic_wrappers/arm/sve/sve_true.hpp>

EVE_NAMESPACE::_
{
  template<typename T, width_type N, std::ptrdiff_t M, callable_options O>
   wide<T, N> rotate_(EVE_REQUIRES(sve_), O const&, wide<T, N> x, index_t<M>)
    requires (sve_abi<abi_t<T, N>> && (M <= N))
  {
    if constexpr (N == fundamental_width_v<T>)
    {
      return svext(x, x, M);
    }
    else
    {
      wide<eve::make_integer_t<sizeof(T), unsigned>, fundamental_width_v<T>> indices{
        [](auto i) { return (i + M) % N; }
      };
      return svtbl(x, indices);
    }
  }
}
