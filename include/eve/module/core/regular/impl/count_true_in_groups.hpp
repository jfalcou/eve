//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/conditional.hpp>
#include <eve/concept/value.hpp>
#include <eve/detail/function/conditional.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/types/top_bits.hpp>

#include <array>

EVE_NAMESPACE::_
{
  template<logical_simd_value L, typename M, conditional_expr C, std::ptrdiff_t G>
  auto count_true_in_groups_emulated(as<L> tgt, M m, C cx, lanes_t<G>) noexcept
  {
    std::array<std::ptrdiff_t, L::size() / G> res {};

    if constexpr( relative_conditional_expr<C> )
    {
      const std::ptrdiff_t begin    = cx.offset(tgt);
      const std::ptrdiff_t end      = begin + cx.count(tgt);
      constexpr std::ptrdiff_t size = L::size();

      EVE_ASSUME((begin >= 0) && (begin <= end) && (end <= size));

      for( std::ptrdiff_t i = begin; i < end; ++i ) res[i / G] += m.get(i);
    }
    else
    {
      auto mask = expand_mask(cx, tgt);
      for( std::ptrdiff_t i = 0; i < L::size(); ++i ) res[i / G] += (m.get(i) && mask.get(i));
    }

    return kumi::to_array(res);
  }

  template<callable_options O, logical_simd_value L, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(cpu_), O const& opts, L m, lanes_t<G> g) noexcept
  {
    if constexpr( emulated_abi<L> ) return count_true_in_groups_emulated(as(m), m, opts[condition_key], g);
    else                            return count_true_in_groups[opts](top_bits {m}, g);
  }

  template<callable_options O, logical_simd_value L, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(cpu_), O const& opts, top_bits<L> m, lanes_t<G> g) noexcept
  {
    if constexpr( emulated_abi<L> ) return count_true_in_groups_emulated(as<L> {}, m, opts[condition_key], g);
  }
}
