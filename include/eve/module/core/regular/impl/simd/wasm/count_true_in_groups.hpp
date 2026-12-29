//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/implementation.hpp>

#include <array>

EVE_NAMESPACE::_
{
  template<unsigned_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_add_wasm(wide<T, N> v, lanes_t<G>) noexcept
    requires(sizeof(T) * G <= 8)
  {
    if constexpr( G == 1 ) return v;
    else
    {
      wide<upgrade_t<T>, N / 2> res;
      if      constexpr( sizeof(T) == 1 ) res = wasm_i16x8_extadd_pairwise_i8x16(v);
      else if constexpr( sizeof(T) == 2 ) res = wasm_i32x4_extadd_pairwise_i16x8(v);
      else
      {
        static_assert(sizeof(T) == 4);

        // NOTE: this leaves some garbage at the top bits, but we just drop it when getting elements.
        res = wasm_i64x2_add(v, wasm_u64x2_shr(v, 32));
      }

      return count_true_in_groups_add_wasm(res, lanes<G / 2>);
    }
  }

  template<callable_options O, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(simd128_), O const& opts, logical<wide<T, N>> m, lanes_t<G> g) noexcept
    requires(wasm_abi<abi_t<T, N>> && G < N)
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    if constexpr( !C::is_complete || !C::is_inverted ) return count_true_in_groups.behavior(cpu_{}, opts, m, g);
    else
    {
      using bits_t = typename logical<wide<T, N>>::bits_type;

      auto counts = count_true_in_groups_add_wasm(m.bits() & bits_t {1}, g);

      std::array<std::ptrdiff_t, N / G> res;
      for( std::ptrdiff_t i = 0; i != N / G; ++i ) res[i] = static_cast<std::uint32_t>(counts.get(i));
      return kumi::to_array(res);
    }
  }
}
