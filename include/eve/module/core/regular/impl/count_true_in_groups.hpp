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
#include <eve/module/core/regular/count_true.hpp>
#include <eve/module/core/regular/logical_and.hpp>
#include <eve/types/top_bits.hpp>

#include <array>
#include <concepts>
#include <cstdint>
#include <type_traits>

EVE_NAMESPACE::_
{
  template<logical_simd_value L, conditional_expr C, std::ptrdiff_t G>
  auto count_true_in_groups_emulated(L m, C cx, lanes_t<G>) noexcept
  {
    std::array<std::ptrdiff_t, L::size() / G> res {};

    if constexpr( relative_conditional_expr<C> )
    {
      const std::ptrdiff_t begin    = cx.offset(as(m));
      const std::ptrdiff_t end      = begin + cx.count(as(m));
      constexpr std::ptrdiff_t size = L::size();

      EVE_ASSUME((begin >= 0) && (begin <= end) && (end <= size));

      for( std::ptrdiff_t i = begin; i < end; ++i ) res[i / G] += m.get(i);
    }
    else
    {
      auto mask = expand_mask(cx, as(m));
      for( std::ptrdiff_t i = 0; i < L::size(); ++i ) res[i / G] += (m.get(i) && mask.get(i));
    }

    return kumi::to_array(res);
  }

  template<std::ptrdiff_t BitsPerElement, std::ptrdiff_t From, std::ptrdiff_t To, std::unsigned_integral Bits>
  constexpr Bits add_adjacent_counts(Bits x) noexcept
  {
    if constexpr( From == To ) return x;
    else
    {
      constexpr Bits mask     = ~Bits {0} / ((Bits {1} << From) + 1);
      constexpr bool sum_fits = 2 * From / BitsPerElement < (std::ptrdiff_t {1} << From);

      if constexpr( From == 1 ) x = x - ((x >> 1) & mask);
      else if constexpr( sum_fits ) x = (x + (x >> From)) & mask;
      else x = (x & mask) + ((x >> From) & mask);

      return add_adjacent_counts<BitsPerElement, 2 * From, To>(x);
    }
  }

  template<callable_options O, logical_simd_value L, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(cpu_), O const& opts, L m, lanes_t<G> g) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    if constexpr( G == L::size() ) return kumi::array<std::ptrdiff_t, 1> {count_true[opts](m)};
    else if constexpr( emulated_abi<L> ) return count_true_in_groups_emulated(m, opts[condition_key], g);
    else if constexpr( aggregated_abi<L> && C::is_complete && C::is_inverted )
    {
      auto [l, h] = m.slice();
      return kumi::cat(count_true_in_groups(l, g), count_true_in_groups(h, g));
    }
    else if constexpr( aggregated_abi<L> )
    {
      auto [l, h]   = m.slice();
      auto [cl, ch] = expand_mask(opts[condition_key], as(m)).slice();
      return kumi::cat(count_true_in_groups[cl](l, g), count_true_in_groups[ch](h, g));
    }
    else if constexpr( top_bits<L>::is_cheap ) return count_true_in_groups[opts](top_bits {m}, g);
    else return count_true_in_groups(m && expand_mask(opts[condition_key], as(m)), g);
  }

  template<callable_options O, logical_simd_value L, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(cpu_), O const& opts, top_bits<L> m, lanes_t<G> g) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;

    if constexpr( G == L::size() ) return kumi::array<std::ptrdiff_t, 1> {count_true[opts](m)};
    else if constexpr( !C::is_complete && relative_conditional_expr<C> )
    {
      return count_true_in_groups(m & top_bits<L> {opts[condition_key]}, g);
    }
    else if constexpr( !C::is_complete || !C::is_inverted )
    {
      return count_true_in_groups(m & top_bits {expand_mask(opts[condition_key], as<L> {})}, g);
    }
    else if constexpr( top_bits<L>::static_bits_size > 64 || top_bits<L>::is_aggregated )
    {
      auto [l, h] = m.slice();
      return kumi::cat(count_true_in_groups(l, g), count_true_in_groups(h, g));
    }
    else
    {
      constexpr std::ptrdiff_t bits_per_element = top_bits<L>::bits_per_element;
      constexpr std::ptrdiff_t bits_per_group   = bits_per_element * G;

      using bits_t = std::conditional_t<(top_bits<L>::static_bits_size > 32), std::uint64_t, std::uint32_t>;

      bits_t bits = m.as_int();
      if constexpr( bits_per_element > 1 ) bits &= ~bits_t {0} / ((bits_t {1} << bits_per_element) - 1);

      bits = add_adjacent_counts<bits_per_element, bits_per_element, bits_per_group>(bits);

      std::array<std::ptrdiff_t, L::size() / G> res;
      for( std::ptrdiff_t i = 0; i != L::size() / G; ++i )
      {
        res[i] = (bits >> (i * bits_per_group)) & ((bits_t {1} << bits_per_group) - 1);
      }
      return kumi::to_array(res);
    }
  }
}
