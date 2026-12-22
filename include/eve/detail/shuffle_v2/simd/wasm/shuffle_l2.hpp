//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/abi.hpp>
#include <eve/detail/intrinsic_wrappers/builtin_shufflevector.hpp>
#include <eve/detail/shuffle_v2/shuffle_v2_driver_fwd.hpp>

EVE_NAMESPACE::_
{
  template<auto Idxs, std::ptrdiff_t G, typename T, width_type N>
  auto wasm_shuffle(wide<T, N> x, wide<T, N> y)
  {
    static_assert(!idxm::has_zeroes(Idxs));

    constexpr auto lanes_of = [](std::ptrdiff_t i)
    {
      constexpr auto           idxs = idxm::replace_we(idxm::expand_group<G>(Idxs), -1);
      constexpr std::ptrdiff_t card = wasm_128_::bytes / sizeof(T);

      if( i >= std::ssize(idxs) ) return std::ptrdiff_t {-1};
      return idxs[i] < N ? idxs[i] : idxs[i] - N + card;
    };

    return builtin_shufflevector<lanes_of>(x.storage(), y.storage());
  }

  template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto shuffle_l2_(EVE_SUPPORTS(simd128_), P p, lanes_t<G> g, wide<T, N> x)
  {
    if constexpr( !P::has_zeroes ) return wasm_shuffle<P::idxs, G>(x, x);
    else                           return shuffle_l2_element_bit_shift(p, g, x);
  }

  template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto shuffle_l2_(EVE_SUPPORTS(simd128_), P, lanes_t<G>, wide<T, N> x, wide<T, N> y)
  {
    if constexpr( !P::has_zeroes ) return wasm_shuffle<P::idxs, G>(x, y);
    else                           return no_matching_shuffle_t {};
  }
}
