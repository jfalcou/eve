//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/abi.hpp>
#include <eve/detail/shuffle_v2/native_shuffle_helpers.hpp>
#include <eve/module/core/regular/bit_cast.hpp>

EVE_NAMESPACE::_
{
  template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto shuffle_l3_rvv_gather(P, lanes_t<G>, wide<T, N> x)
  {
    constexpr auto idxs = idxm::expand_group<G>(idxm::replace_we(P::idxs, 0));

    if constexpr( idxs.size() != N || (sizeof(T) == 1 && N > 256) ) return no_matching_shuffle;
    else
    {
      using u_t  = wide<as_integer_t<T, unsigned>, N>;
      auto table = make_idx_mask<idxs>(as<u_t> {});
      return bit_cast(u_t(__riscv_vrgather(bit_cast(x, as<u_t> {}), table, N)), as(x));
    }
  }

  template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto shuffle_l3_(EVE_SUPPORTS(rvv_), P p, lanes_t<G> g, wide<T, N> x)
  requires rvv_abi<abi_t<T, N>>
  {
    return shuffle_l3_rvv_gather(p, g, x);
  }
}
