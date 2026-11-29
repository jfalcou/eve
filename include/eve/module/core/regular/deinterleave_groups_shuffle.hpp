//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/concept/vectorized.hpp>
#include <eve/utility/overload.hpp>
#include <eve/utility/pattern.hpp>

EVE_NAMESPACE
{
//TODO DOC
//================================================================================================
//! @addtogroup eve_core_simd
//! @{
//! @var deinterleave_groups_shuffle
//!
//! @brief Callable object for a deinterleave groups shuffle
//!
//! deinterleaves elements from one or two registers
//!
//! Accepts either a register and a group size or two registers and a group size
//! group is how many elements are treated as one chunk, example:
//!
//! 01234567,  group_size = 1  ==> 02461235
//! 0123 4567, group_size = 2  ==> 01452367
//! @}
//================================================================================================
template<typename Options>
struct deinterleave_groups_shuffle_t : callable<deinterleave_groups_shuffle_t, Options>
{
  template<typename T, width_type N, std::ptrdiff_t G>
  EVE_ABI constexpr wide<T, N> operator()(wide<T, N> v, lanes_t<G>) const
  requires(G <= N)
  {
    return EVE_DISPATCH_CALL(v, lanes<G>);
  }

  template<typename T, width_type N, std::ptrdiff_t G>
  EVE_ABI constexpr wide<T, N * 2> operator()(wide<T, N> v0, wide<T, N> v1, lanes_t<G>) const
  requires(G <= N * 2)
  {
    return EVE_DISPATCH_CALL(v0, v1, lanes<G>);
  }

  EVE_CALLABLE_OBJECT(deinterleave_groups_shuffle_t, deinterleave_groups_shuffle_);
};

inline constexpr auto deinterleave_groups_shuffle = functor<deinterleave_groups_shuffle_t>;

template<std::ptrdiff_t G, width_type N>
requires(G <= N) inline constexpr auto deinterleave_groups_shuffle_pattern = fix_pattern<N>(
    [](int i, int size)
    {
      if( size == G ) return i;

      int const group_n   = size / G;
      int const group_i   = i / G;
      int const group_pos = i % G;

      int take_from_group = 0;

      if( i < size / 2 ) take_from_group = group_i * 2;
      else take_from_group = (group_i - group_n / 2) * 2 + 1;

      return take_from_group * (int)G + group_pos;
    });
}

#include <eve/module/core/regular/impl/generic/deinterleave_groups_shuffle.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/regular/impl/simd/x86/deinterleave_groups_shuffle.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/neon/deinterleave_groups_shuffle.hpp>
#endif
