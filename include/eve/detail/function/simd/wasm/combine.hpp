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

EVE_NAMESPACE::_
{
  template<typename T, width_type N>
  wide<T, N * 2> combine(simd128_ const&, wide<T, N> const& l, wide<T, N> const& h) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    using that_t = wide<T, N * 2>;

    if constexpr( N * sizeof(T) == wasm_128_::bytes ) return typename that_t::storage_type {l, h};
    else
    {
      constexpr std::ptrdiff_t card = wasm_128_::bytes / sizeof(T);
      constexpr auto lanes_of = [](std::ptrdiff_t i)
      { return i < N ? i : i < 2 * N ? i - N + card : std::ptrdiff_t {-1}; };

      return builtin_shufflevector<lanes_of>(l.storage(), h.storage());
    }
  }
}
