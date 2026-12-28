//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/category.hpp>
#include <eve/detail/implementation.hpp>

#include <array>

EVE_NAMESPACE::_
{
  template<signed_integral_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_add_neon(wide<T, N> v, lanes_t<G>) noexcept
  {
    if constexpr( G == 1 ) return v;
    else
    {
      using up_t = wide<upgrade_t<T>, N / 2>;

      constexpr auto c = categorize<wide<T, N>>();

      up_t res;
      if      constexpr( c == category::int8x8  ) res = vpaddl_s8(v);
      else if constexpr( c == category::int8x16 ) res = vpaddlq_s8(v);
      else if constexpr( c == category::int16x4 ) res = vpaddl_s16(v);
      else if constexpr( c == category::int16x8 ) res = vpaddlq_s16(v);
      // else if constexpr( c == category::int32x2 ) res = vpaddl_s32(v);
      else if constexpr( c == category::int32x4 ) res = vpaddlq_s32(v);

      return count_true_in_groups_add_neon(res, lanes<G / 2>);
    }
  }

  template<callable_options O, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(neon128_), O const& opts, logical<wide<T, N>> m, lanes_t<G> g) noexcept
    requires(arm_abi<abi_t<T, N>> && G < N)
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    if constexpr( !C::is_complete || !C::is_inverted ) return count_true_in_groups.behavior(cpu_{}, opts, m, g);
    else
    {
      using i_t = wide<as_integer_t<T, signed>, N>;

      auto sums = count_true_in_groups_add_neon(bit_cast(m, as<i_t> {}), g);

      std::array<std::ptrdiff_t, N / G> res;
      for( std::ptrdiff_t i = 0; i != N / G; ++i ) res[i] = -static_cast<std::ptrdiff_t>(sums.get(i));
      return kumi::to_array(res);
    }
  }
}
