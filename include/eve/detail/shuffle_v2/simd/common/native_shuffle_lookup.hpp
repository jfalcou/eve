//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/shuffle_v2/native_shuffle_helpers.hpp>
#include <eve/detail/shuffle_v2/shuffle_l2.hpp>
#include <eve/detail/shuffle_v2/shuffle_l3.hpp>
#include <eve/detail/shuffle_v2/shuffle_l4_l5.hpp>
#include <eve/detail/shuffle_v2/shuffle_l6_l7.hpp>
#include <eve/detail/shuffle_v2/shuffle_l_fallback.hpp>

EVE_NAMESPACE::_
{

template<typename T, std::ptrdiff_t G, std::ptrdiff_t... I, callable_options O>
 auto
native_shuffle_lookup_(EVE_REQUIRES(cpu_), O const&, pattern_t<I...>, lanes_t<G> g, T x, auto... xs)
{
  constexpr auto p = expanded_pattern<T, G, I...>;

  // l0 and l1 are handled by the driver
  if constexpr( auto r = invoke_shuffle(shuffle_l2, p, g, x, xs...); matched_shuffle<decltype(r)> )
  {
    return kumi::tuple {r, eve::index<2>};
  }
  else if constexpr( auto r = invoke_shuffle(shuffle_l3, p, g, x, xs...);
                     matched_shuffle<decltype(r)> )
  {
    return kumi::tuple {r, eve::index<3>};
  }
  else if constexpr( auto r = invoke_shuffle_multilevel(shuffle_l4_l5, p, g, x, xs...);
                     matched_shuffle<decltype(get<0>(r))> )
  {
    return r;
  }
  else if constexpr( auto r = invoke_shuffle_multilevel(shuffle_l6_l7, p, g, x, xs...);
                     matched_shuffle<decltype(get<0>(r))> )
  {
    return r;
  }
  else if constexpr( auto r = invoke_shuffle_multilevel(shuffle_l_fallback, p, g, x, xs...);
                     matched_shuffle<decltype(get<0>(r))> )
  {
    return r;
  }
  else return kumi::tuple {no_matching_shuffle, eve::index<-1>};
}
}
