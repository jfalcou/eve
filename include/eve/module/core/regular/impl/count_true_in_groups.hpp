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
#include <bit>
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
      auto mask = cx.mask(as(m));
      for( std::ptrdiff_t i = 0; i < L::size(); ++i ) res[i / G] += (m.get(i) && mask.get(i));
    }

    return kumi::to_array(res);
  }

  template<typename T, width_type N>
  auto count_true_in_groups_wide_to_array(wide<T, N> counts) noexcept
  {
    std::array<std::ptrdiff_t, N> res;
    for( std::ptrdiff_t i = 0; i != N; ++i ) res[i] = counts.get(i);
    return kumi::to_array(res);
  }

  constexpr bool count_true_in_groups_popcount_is_faster() noexcept
  {
    return current_api >= sse4_2 || current_api >= vsx || current_api == simd128;
  }

  // The classic parallel bit count, stopped at the size of a group.
  // Henry S. Warren, Hacker's Delight, "Counting 1-Bits"
  // https://graphics.stanford.edu/~seander/bithacks.html#CountBitsSetParallel
  template<std::ptrdiff_t GroupSize, std::unsigned_integral Bits>
  constexpr Bits count_true_in_groups_reduce_bit_count(Bits x) noexcept
  {
    if constexpr( GroupSize == 1 ) return x;
    else
    {
      constexpr std::ptrdiff_t half = GroupSize / 2;
      constexpr Bits           mask = ~Bits {0} / ((Bits {1} << half) + 1);

      x = count_true_in_groups_reduce_bit_count<half>(x);

      if      constexpr( half == 1 ) return x - ((x >> 1) & mask);
      else if constexpr( half == 2 ) return (x & mask) + ((x >> 2) & mask);
      else                           return (x + (x >> half)) & mask;
    }
  }

  template<callable_options O, logical_simd_value L, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(cpu_), O const& opts, L m, lanes_t<G> g) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;

         if constexpr( C::is_complete && !C::is_inverted ) return kumi::array<std::ptrdiff_t, L::size() / G> {};
    else if constexpr( G == L::size() ) return kumi::array<std::ptrdiff_t, 1> {count_true[opts](m)};
    else if constexpr( emulated_abi<L> ) return count_true_in_groups_emulated(m, opts[condition_key], g);
    else if constexpr( !C::is_complete || !C::is_inverted )
    {
      return count_true_in_groups(m && opts[condition_key].mask(as(m)), g);
    }
    else
    {
      static_assert(aggregated_abi<L>);

      auto [l, h] = m.slice();
      return kumi::cat(count_true_in_groups(l, g), count_true_in_groups(h, g));
    }
  }

  template<callable_options O, logical_simd_value L, std::ptrdiff_t G>
  auto count_true_in_groups_(EVE_REQUIRES(cpu_), O const& opts, top_bits<L> m, lanes_t<G> g) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;

         if constexpr( C::is_complete && !C::is_inverted ) return kumi::array<std::ptrdiff_t, L::size() / G> {};
    else if constexpr( G == L::size() ) return kumi::array<std::ptrdiff_t, 1> {count_true[opts](m)};
    else if constexpr( !C::is_complete && relative_conditional_expr<C> )
    {
      return count_true_in_groups(m & top_bits<L> {opts[condition_key]}, g);
    }
    else if constexpr( !C::is_complete || !C::is_inverted )
    {
      return count_true_in_groups(m & top_bits {opts[condition_key].mask(as<L> {})}, g);
    }
    else if constexpr( top_bits<L>::is_aggregated )
    {
      auto [l, h] = m.slice();
      return kumi::cat(count_true_in_groups(l, g), count_true_in_groups(h, g));
    }
    else
    {
      static_assert(top_bits<L>::static_bits_size <= 64);

      constexpr std::ptrdiff_t bits_per_element = top_bits<L>::bits_per_element;
      constexpr std::ptrdiff_t bits_per_group   = bits_per_element * G;

      using bits_t = _::conditional_t<(top_bits<L>::static_bits_size > 32), std::uint64_t, std::uint32_t>;

      constexpr bits_t one_group       = (bits_t {1} << bits_per_group) - 1;
      constexpr bits_t one_per_element = ~bits_t {0} / ((bits_t {1} << bits_per_element) - 1);

      bits_t bits = m.as_int();

      std::array<std::ptrdiff_t, L::size() / G> res;
      if constexpr( count_true_in_groups_popcount_is_faster() && (G >= 4 || (G == 2 && L::size() == 4)) )
      {
        for( std::ptrdiff_t i = 0; i != L::size() / G; ++i )
        {
          res[i] = std::popcount((bits >> (i * bits_per_group)) & one_group) / bits_per_element;
        }
      }
      else
      {
        bits = count_true_in_groups_reduce_bit_count<bits_per_group>(bits & one_per_element);
        for( std::ptrdiff_t i = 0; i != L::size() / G; ++i )
        {
          res[i] = (bits >> (i * bits_per_group)) & one_group;
        }
      }
      return kumi::to_array(res);
    }
  }
}
