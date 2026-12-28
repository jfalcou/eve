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
#include <eve/module/core/regular/popcount.hpp>
#include <eve/types/top_bits.hpp>

#include <array>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(vmx_), O const& opts, logical<wide<T, N>> m, lanes_t<G> g) noexcept
    requires(ppc_abi<abi_t<T, N>> && G < N)
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    if      constexpr( !C::is_complete || !C::is_inverted ) return count_true_in_groups.behavior(cpu_{}, opts, m, g);
    else if constexpr( current_api < vsx_2_07             ) return count_true_in_groups(top_bits {m}, g);
    else
    {
      using bits_t   = typename logical<wide<T, N>>::bits_type;
      using groups_t = wide<make_integer_t<sizeof(T) * G, unsigned>, N / G>;

      auto counts = popcount(bit_cast(m.bits() & bits_t {1}, as<groups_t> {}));

      std::array<std::ptrdiff_t, N / G> res;
      for( std::ptrdiff_t i = 0; i != N / G; ++i ) res[i] = counts.get(i);
      return kumi::to_array(res);
    }
  }
}
