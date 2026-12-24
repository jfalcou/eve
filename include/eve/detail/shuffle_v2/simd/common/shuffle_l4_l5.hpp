//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/abi.hpp>
#include <eve/detail/wide_forward.hpp>
#include <eve/detail/shuffle_v2/shuffle_v2_driver_fwd.hpp>

EVE_NAMESPACE::_
{

template<typename P, simd_value T, std::ptrdiff_t G>
 auto
shuffle_l4_broadcast_lane_set_get(P, lanes_t<G>, T x)
{
  constexpr auto lane = idxm::is_lane_broadcast(P::idxs);

  if constexpr( !lane || G > 1 ) return kumi::tuple {no_matching_shuffle, eve::index<-1>};
  else return kumi::tuple {T {x.get(*lane)}, eve::index<4>};
}

template<typename P, typename T, width_type N, std::ptrdiff_t G>
 auto
shuffle_l5_shuffle_and_0(P p, lanes_t<G> g, wide<T, N> x, wide<T, N> y)
{
  if constexpr( !P::has_zeroes ) return kumi::tuple {no_matching_shuffle, eve::index<-1>};
  else
  {
    constexpr auto no_na = idxm::replace_na(P::idxs, we_);
    auto shuffled        = shuffle_l<2>(x, y, g, idxm::to_pattern<no_na>());
    return kumi::tuple {shuffled & is_na_or_we_mask(p, g, eve::as(x)), eve::index<5>};
  }
}

}
