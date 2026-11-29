//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/abi.hpp>
#include <eve/module/core/detail/basic_shuffle.hpp>
#include <eve/module/core/regular/bit_width.hpp>
#include <eve/module/core/regular/combine.hpp>
#include <eve/utility/product_type.hpp>

EVE_NAMESPACE::_
{
//==============================================================================================
// Classify a pattern as a deinterleave_groups
template<std::ptrdiff_t... I>
inline constexpr auto is_deinterleave_groups_shuffle = []()
{
  // List all possible patterns for a current size
  constexpr auto sz = sizeof...(I);
  constexpr auto x  = []<std::size_t... N>(std::index_sequence<N...>)
  {
    return kumi::make_tuple(deinterleave_groups_shuffle_pattern<sz / (1 << (N + 1)), sz>...);
  }
  (std::make_index_sequence<std::bit_width(sz) - 1> {});

  // Find the fitting one
  constexpr auto idx = kumi::locate(x, [](auto p) { return p == pattern<I...>; });
  constexpr auto l   = idx == kumi::size_v<decltype(x)> ? -1 : static_cast<std::ptrdiff_t>(idx);
  return lanes_t<sz / (1 << (l + 1))> {};
}();

template<typename T, width_type N, std::ptrdiff_t G>
 auto
deinterleave_groups_shuffle_as_doubles(wide<T, N> v, lanes_t<G>)
{
  using doubles = wide<double, N * sizeof(T) / 8>;

  auto cast_v = bit_cast(v, eve::as<doubles> {});

  auto res = deinterleave_groups_shuffle(cast_v, lanes<G * sizeof(T) / 8>);

  return bit_cast(res, as(v));
}

template<width_type N, std::ptrdiff_t G>
 auto
deinterleave_groups_shuffle_as_doubles(wide<float, N> v0, wide<float, N> v1, lanes_t<G>)
{
  using doubles = wide<double, N / 2>;

  auto cast_v0 = bit_cast(v0, eve::as<doubles> {});
  auto cast_v1 = bit_cast(v1, eve::as<doubles> {});

  auto res = deinterleave_groups_shuffle(cast_v0, cast_v1, lanes<G / 2>);

  return bit_cast(res, as<wide<float, N * 2>> {});
}

template<typename T, width_type N, std::ptrdiff_t G, callable_options O>
 auto
deinterleave_groups_shuffle_(EVE_REQUIRES(cpu_), O const&, wide<T, N> v, lanes_t<G>) requires(G <= N)
{
  if constexpr( G >= N / 2 ) return v;
  else if constexpr( aggregated_abi<wide<T, N>> )
  {
    auto [v0, v1] = v.slice();
    return deinterleave_groups_shuffle(v0, v1, lanes<G>);
  }
  else if constexpr( bundle_abi<abi_t<T, N>> )
  {
    return wide<T, N>(
        kumi::map([](auto _v) { return deinterleave_groups_shuffle(_v, lanes<G>); }, v));
  }
  else { return basic_shuffle(v, deinterleave_groups_shuffle_pattern<G, N>); }
}

template<typename T, width_type N, std::ptrdiff_t G, callable_options O>
 auto
deinterleave_groups_shuffle_(EVE_REQUIRES(cpu_), O const&,
                             wide<T, N> v0,
                             wide<T, N> v1,
                             lanes_t<G>) requires(G <= N * 2)
{
  using res_t = wide<T, N * 2>;

  if constexpr( G >= N ) return eve::combine(v0, v1);
  else if constexpr( bundle_abi<abi_t<T, N>> )
  {
    return res_t(kumi::map(
        [](auto _v0, auto _v1) { return deinterleave_groups_shuffle(_v0, _v1, lanes<G>); }, v0, v1));
  }
  else if constexpr( !emulated_abi<wide<T, N>> && G == (N / 2) )
  {
    auto [a0, b0] = v0.slice();
    auto [a1, b1] = v1.slice();
    v0            = eve::combine(a0, a1);
    v1            = eve::combine(b0, b1);
    return eve::combine(v0, v1);
  }
  else if constexpr( !emulated_abi<wide<T, N>> )
  {
    v0 = deinterleave_groups_shuffle(v0, lanes<G>);
    v1 = deinterleave_groups_shuffle(v1, lanes<G>);
    return deinterleave_groups_shuffle(v0, v1, lanes<N / 2>);
  }
  else
  {
    res_t r;

    int o = 0;

    // Set first half
    for( int i = 0; i != N; i += 2 * G )
    {
      for( int j = 0; j != G; ++j ) r.set(o++, v0.get(i + j));
    }
    for( int i = 0; i != N; i += 2 * G )
    {
      for( int j = 0; j != G; ++j ) r.set(o++, v1.get(i + j));
    }

    // Set second half
    for( int i = 0; i != N; i += 2 * G )
    {
      for( int j = 0; j != G; ++j ) r.set(o++, v0.get(i + j + G));
    }
    for( int i = 0; i != N; i += 2 * G )
    {
      for( int j = 0; j != G; ++j ) r.set(o++, v1.get(i + j + G));
    }

    return r;
  }
}
}
