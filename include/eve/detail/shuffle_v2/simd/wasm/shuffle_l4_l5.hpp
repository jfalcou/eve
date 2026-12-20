//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/abi.hpp>
#include <eve/detail/shuffle_v2/shuffle_v2_driver_fwd.hpp>

EVE_NAMESPACE::_
{
  template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G, callable_options O>
  auto shuffle_l4_l5_(EVE_REQUIRES(simd128_), O const&, P p, lanes_t<G> g, wide<T, N> x, wide<T, N> y)
    requires(P::out_reg_size == P::reg_size)
  {
    return shuffle_l5_shuffle_and_0(p, g, x, y);
  }
}
