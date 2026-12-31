//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/intrinsic_wrappers/arm/sve/sve_as_sizeless.hpp>
#include <eve/module/core/regular/if_else.hpp>

EVE_NAMESPACE::_
{

template<typename P, typename T, width_type N, std::ptrdiff_t G>
auto
shuffle_l2_svdup(P, eve::lanes_t<G>, eve::wide<T, N> x)
{
  constexpr auto lane = idxm::is_lane_broadcast(P::idxs);

  if constexpr( !lane || G > 1 ) return no_matching_shuffle;
  else
  {
    constexpr std::ptrdiff_t m = *lane;
    if constexpr( sizeof(T) == 8 ) return eve::wide<T, N> {svdup_lane_u64(x, m)};
    else if constexpr( sizeof(T) == 4 ) return eve::wide<T, N> {svdup_lane_u32(x, m)};
    else if constexpr( sizeof(T) == 2 ) return eve::wide<T, N> {svdup_lane_u16(x, m)};
    else if constexpr( sizeof(T) == 1 ) return eve::wide<T, N> {svdup_lane_u8(x, m)};
  }
}

template<typename P, simd_value T, std::ptrdiff_t G>
auto
shuffle_l2_svrev(P, eve::lanes_t<G>, T x)
{
  if constexpr( P::g_size > 8 || !idxm::is_reverse(P::idxs) ) return no_matching_shuffle;
  else if constexpr( arithmetic_simd_value<T> ) return T {svrev(x)};
  else
  {
    if constexpr( P::g_size == 1 ) return T {svrev_b8(x)};
    else if constexpr( P::g_size == 2 ) return T {svrev_b16(x)};
    else if constexpr( P::g_size == 4 ) return T {svrev_b32(x)};
    else if constexpr( P::g_size == 8 ) return T {svrev_b64(x)};
  }
}

template<typename P, typename T, width_type N, std::ptrdiff_t G>
auto
shuffle_l2_svrevbhw(P, eve::lanes_t<G>, eve::wide<T, N> _x)
{
  constexpr std::ptrdiff_t reverse_size = P::most_repeated.size() * P::g_size;
  if constexpr( reverse_size > 8 ) return no_matching_shuffle;
  else if constexpr( !idxm::is_reverse(P::most_repeated) ) return no_matching_shuffle;
  else
  {
    auto x  = up_element_size_to(_x, eve::lanes<reverse_size>);
    using U = decltype(x);

    auto m = sve_true<T>();

    if constexpr( P::g_size == 1 ) return U {svrevb_x(m, x)};
    else if constexpr( P::g_size == 2 ) return U {svrevh_x(m, x)};
    else if constexpr( P::g_size == 4 ) return U {svrevw_x(m, x)};
  }
}

template<typename P, typename T, width_type N, std::ptrdiff_t G>
auto
shuffle_l2_svext_self(P, eve::lanes_t<G>, eve::wide<T, N> x)
{
  constexpr auto point = idxm::is_rotate(P::idxs);
  if constexpr( !point ) return no_matching_shuffle;
  else
  {
    constexpr std::uint64_t m = (P::idxs.size() - *point) * G;
    x                         = svext(x, x, m);
    return x;
  }
}

template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G, callable_options O>
 auto
shuffle_l2_(EVE_REQUIRES(sve_), O const&, P p, lanes_t<G> g, wide<T, N> x)
{
  if constexpr( auto r = shuffle_l2_element_bit_shift(p, g, x); matched_shuffle<decltype(r)> )
  {
    return r;
  }
  else if constexpr( auto r = shuffle_l2_svdup(p, g, x); matched_shuffle<decltype(r)> ) return r;
  else if constexpr( auto r = shuffle_l2_svrev(p, g, x); matched_shuffle<decltype(r)> ) return r;
  else if constexpr( auto r = shuffle_l2_svrevbhw(p, g, x); matched_shuffle<decltype(r)> ) return r;
  else if constexpr( auto r = shuffle_l2_svext_self(p, g, x); matched_shuffle<decltype(r)> )
  {
    return r;
  }
  else return no_matching_shuffle;
}

template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G, callable_options O>
 auto
shuffle_l2_(EVE_REQUIRES(sve_), O const&, P p, lanes_t<G> g, logical<wide<T, N>> x)
{
  if constexpr( auto r = shuffle_l2_svrev(p, g, x); matched_shuffle<decltype(r)> ) { return r; }
  else return no_matching_shuffle;
}

template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
 auto
shuffle_l2_sve_blend(P, lanes_t<G>, wide<T, N> x, wide<T, N> y)
{
  // NOTE: no zeroing blend on sve
  if constexpr( !idxm::is_blend(P::idxs, N / G) ) return no_matching_shuffle;
  else
  {
    eve::logical<wide<T, N>> m([](int i, int size) { return P::idxs[i / G] >= size / G; });
    return wide<T, N> {svsel(m, sve_as_sizeless(y), sve_as_sizeless(x))};
  }
}

template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
 auto
shuffle_l2_sve_ext_2(P, lanes_t<G>, wide<T, N> x, wide<T, N> y)
{
  constexpr auto starts_from = idxm::is_in_order(P::idxs);
  if constexpr( !starts_from ) return no_matching_shuffle_t {};
  else
  {
    constexpr std::uint64_t m = *starts_from * G;
    x                         = svext(x, y, m);
    return x;
  }
}

template<typename P, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G, callable_options O>
 auto
shuffle_l2_(EVE_REQUIRES(sve_), O const&, P p, lanes_t<G> g, wide<T, N> x, wide<T, N> y)
requires(P::out_reg_size == P::reg_size)
{
  if constexpr( auto r = shuffle_l2_sve_blend(p, g, x, y); matched_shuffle<decltype(r)> )
  {
    return r;
  }
  else if constexpr( auto r = shuffle_l2_sve_ext_2(p, g, x, y); matched_shuffle<decltype(r)> )
  {
    return r;
  }
  else return no_matching_shuffle_t {};
}

}
