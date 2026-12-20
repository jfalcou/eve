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

template<typename P, typename T, width_type N, std::ptrdiff_t G>
 auto
shuffle_l3_and_0(P p, lanes_t<G> g, wide<T, N> x)
{
  if constexpr( !idxm::is_just_zeroes_replaced(P::idxs) ) return no_matching_shuffle;
  else { return x & is_na_or_we_mask(p, g, eve::as(x)); }
}

template<typename P, typename T, width_type N, std::ptrdiff_t G>
 auto
shuffle_l3_shuffle_and_0(P p, lanes_t<G> g, wide<T, N> x, wide<T, N> y)
{
  if constexpr( !P::has_zeroes ) return no_matching_shuffle;
  else
  {
    constexpr auto no_na = idxm::replace_na(P::idxs, we_);
    return shuffle_l<2>(x, y, g, idxm::to_pattern<no_na>()) & is_na_or_we_mask(p, g, eve::as(x));
  }
}

template<typename P, typename T, width_type N, std::ptrdiff_t G>
 auto
shuffle_l3_slide_with_0(P, lanes_t<G> g, wide<T, N> x)
{
  if constexpr( constexpr auto p = idxm::slide_as_slide2_with_0(P::idxs); !p )
    return no_matching_shuffle;
  else { return shuffle_l<2>(x, wide<T, N> {0}, g, idxm::to_pattern<*p>()); }
}

}
