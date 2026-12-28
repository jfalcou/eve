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
#include <eve/types/top_bits.hpp>

#include <array>

EVE_NAMESPACE::_
{
  template<callable_options O, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(rvv_), O const& opts, logical<wide<T, N>> m, lanes_t<G> g) noexcept
    requires(rvv_abi<abi_t<T, N>> && G < N)
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    if      constexpr( !C::is_complete || !C::is_inverted ) return count_true_in_groups.behavior(cpu_{}, opts, m, g);
    else
    {
      std::array<std::ptrdiff_t, N / G> res;

      std::ptrdiff_t before = 0;
      for( std::ptrdiff_t i = 0; i != N / G; ++i )
      {
        std::ptrdiff_t upto = __riscv_vcpop(m, (i + 1) * G);
        res[i] = upto - before;
        before = upto;
      }
      return kumi::to_array(res);
    }
  }

  template<callable_options O, arithmetic_scalar_value T, width_type N, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(rvv_), O const& opts, top_bits<logical<wide<T, N>>> m, lanes_t<G> g) noexcept
    requires(rvv_abi<abi_t<T, N>> && G < N)
  {
    return count_true_in_groups[opts](m.storage, g);
  }
}
