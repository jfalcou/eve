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

template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G, callable_options O>
 auto
shuffle_l4_l5_(EVE_REQUIRES(sve_), O const&, P p, lanes_t<G> g, logical<wide<T, N>> x)
{
  if constexpr( auto r = shuffle_l4_broadcast_lane_set_get(p, g, x);
                matched_shuffle<decltype(get<0>(r))> )
  {
    return r;
  }
  else return kumi::tuple {no_matching_shuffle, eve::index<-1>};
}

}
