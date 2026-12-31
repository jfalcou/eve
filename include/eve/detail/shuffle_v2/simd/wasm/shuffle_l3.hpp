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
  auto shuffle_l3_(EVE_REQUIRES(simd128_), O const&, P, lanes_t<G>, wide<T, N> x)
  {
    return wasm_shuffle<idxm::replace_na(P::idxs, N / G), G>(x, wide<T, N> {0});
  }
}
