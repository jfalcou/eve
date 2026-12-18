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

template<arithmetic_scalar_value T, width_type N, std::ptrdiff_t... I>
 wide<T, N>
                sve_tbl(wide<T, N> x, pattern_t<I...>)
{
  wide<T, N> table {I...};
  return svtbl(x, table);
}

template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
 auto
shuffle_l3_svetbl(P, lanes_t<G>, wide<T, N> x)
{
  constexpr auto table_idxs =
      idxm::to_pattern<idxm::expand_group<G>(idxm::replace_we(P::idxs, eve::na_))>();

  return sve_tbl(x, table_idxs);
}

template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G, callable_options O>
 auto
shuffle_l3_(EVE_REQUIRES(sve_), O const&, P p, lanes_t<G> g, wide<T, N> x)
{
  return shuffle_l3_svetbl(p, g, x);
}

}
