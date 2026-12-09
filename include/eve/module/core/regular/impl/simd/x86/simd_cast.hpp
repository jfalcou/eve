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
template<callable_options O, logical_simd_value T, logical_simd_value U>
 constexpr U
simd_cast_(EVE_REQUIRES(avx512_), O const&, T x, eve::as<U>)
requires(!aggregated_abi<T> && !aggregated_abi<U>)
{
  using s_t = typename U::storage_type;
  return s_t {static_cast<typename s_t::type>(x.storage().value)};
}

template<callable_options O, logical_simd_value T, logical_simd_value U>
 constexpr U
simd_cast_(EVE_REQUIRES(avx512_), O const&, T x, eve::as<U> tgt)
requires(aggregated_abi<T> || aggregated_abi<U>)
{
  if constexpr( T::size() < U::size() ) return simd_cast(eve::combine(x, T {false}), tgt);
  else if constexpr( T::size() > U::size() ) return simd_cast(x.slice(lower_), tgt);
  else
  {
    using half_t = decltype(U {}.slice(lower_));
    auto [l, h]  = x.slice();
    return U {simd_cast(l, as<half_t> {}), simd_cast(h, as<half_t> {})};
  }
}

}
