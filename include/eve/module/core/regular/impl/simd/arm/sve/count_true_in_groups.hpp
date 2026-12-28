//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/detail/intrinsic_wrappers/arm/sve/sve_true.hpp>
#include <eve/module/core/regular/count_true.hpp>
#include <eve/types/top_bits.hpp>

#include <array>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(sve_), O const& opts, logical<wide<T, N>> m, lanes_t<G> g) noexcept
    requires(sve_abi<abi_t<T, N>> && G < N)
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    if      constexpr( !C::is_complete || !C::is_inverted ) return count_true_in_groups.behavior(cpu_{}, opts, m, g);
    else if constexpr( N / G <= 4 || sizeof(T) * G > 8    )
    {
      std::array<std::ptrdiff_t, N / G> res;
      for( std::ptrdiff_t i = 0; i != N / G; ++i ) res[i] = count_true[keep_between(i * G, (i + 1) * G)](m);
      return kumi::to_array(res);
    }
    else
    {
      using bits_t  = typename logical<wide<T, N>>::bits_type;
      using group_t = make_integer_t<sizeof(T) * G, unsigned>;

      bits_t ones;
      if      constexpr( sizeof(T) == 1 ) ones = svdup_u8_z(m, 1);
      else if constexpr( sizeof(T) == 2 ) ones = svdup_u16_z(m, 1);
      else if constexpr( sizeof(T) == 4 ) ones = svdup_u32_z(m, 1);
      else if constexpr( sizeof(T) == 8 ) ones = svdup_u64_z(m, 1);

      wide<group_t, N / G> counts = svcnt_x(sve_true<T>(), bit_cast(ones, as<wide<group_t, N / G>> {}));

      std::array<std::ptrdiff_t, N / G> res;
      for( std::ptrdiff_t i = 0; i != N / G; ++i ) res[i] = counts.get(i);
      return kumi::to_array(res);
    }
  }

  template<callable_options O, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(sve_), O const& opts, top_bits<logical<wide<T, N>>> m, lanes_t<G> g) noexcept
    requires(sve_abi<abi_t<T, N>> && G < N)
  {
    return count_true_in_groups[opts](bit_cast(m.storage, as<logical<wide<T, N>>> {}), g);
  }
}
