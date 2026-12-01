//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

EVE_NAMESPACE::_
{

template<typename P, typename T, width_type N, std::ptrdiff_t G>
auto shuffle_l2_ppc_vec_splat(P, eve::lanes_t<G>, eve::wide<T, N> x)
{
  constexpr auto lane = idxm::is_lane_broadcast(P::idxs);

  if constexpr( !lane || G > 1 ) return no_matching_shuffle;
  else
  {
    constexpr std::ptrdiff_t m = *lane;
    return vec_splat(x.storage(), m);
  }
}

template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G, callable_options O>
auto shuffle_l2_(EVE_REQUIRES(vmx_), O const&, P p, lanes_t<G> g, wide<T, N> x)
{
  if constexpr( auto r = shuffle_l2_element_bit_shift(p, g, x); matched_shuffle<decltype(r)> )
  {
    return r;
  }
  else if constexpr( auto r = shuffle_l2_ppc_vec_splat(p, g, x); matched_shuffle<decltype(r)> )
  {
    return r;
  }
  else return no_matching_shuffle_t {};
}

}
