//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/options.hpp>
#include <eve/detail/intrinsic_wrappers/builtin_shufflevector.hpp>
#include <eve/detail/implementation.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, typename T, width_type N, typename Slice>
  auto slice_(EVE_REQUIRES(simd128_), O const&, wide<T, N> a, Slice) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    if constexpr( Slice::value )
    {
      constexpr auto lanes_of = [](std::ptrdiff_t i)
      { return i < N / 2 ? i + N / 2 : std::ptrdiff_t {-1}; };

      return wide<T, N / 2>(builtin_shufflevector<lanes_of>(a.storage(), a.storage()));
    }
    else return wide<T, N / 2>(a.storage());
  }

  template<callable_options O, typename T, width_type N>
  auto slice_(EVE_REQUIRES(simd128_), O const&, wide<T, N> a) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    std::array<wide<T, N / 2>, 2> that {slice(a, lower_), slice(a, upper_)};
    return that;
  }
}
