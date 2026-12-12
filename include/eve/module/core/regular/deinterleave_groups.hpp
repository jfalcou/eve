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
#include <eve/utility/product_type.hpp>

EVE_NAMESPACE
{
//TODO DOC
//================================================================================================
//! @addtogroup eve_core
//! @{
//!    @var deinterleave_groups
//!
//!    @brief Callabe object that deinterleaves values in n wides
//!
//!    This is a generalization of deinterleave_groups_shuffle for n wides.
//!
//!    The different name comes from for 2 wides - this returns a tuple of 2 wides and a shuffle
//!    returns an aggregate
//!
//!    First parameter is lanes_t<N> group_size - how many elements we consider one element
//!    After that you pass n simd values.
//!    Together those n simd values have interleaved values.
//!    We return a tuple of wides, where all values are separated between individual wides.
//!
//!    NOTE: you can think of this function as AoS to SoA, where all fields have the same size.
//!          group is the size of the field in wide elements.
//!
//!    Examples (one letter is a group - first parameter, group order is preserved):
//!      ABAB'ABAB ABAB'ABAB  => [AAAA'AAAA BBBB'BBBB]
//!      ABCA BCAB CABC       => [AAAA BBBB CCCC]
//!      ABCD'EABC DEAB'CDEA BCDE'ABCD EABC'DEA BCDE'ABCD => [Ax8 Bx8 Cx8 Dx8 Ex8]
//!
//!    **Required header:** `#include <eve/module/core.hpp>`
//!
//! @}
//================================================================================================
template<typename Options>
struct deinterleave_groups_t : callable<deinterleave_groups_t, Options>
{
  template<std::ptrdiff_t G, simd_value T, std::same_as<T>... Ts>
  EVE_ABI constexpr kumi::tuple<T, Ts...>
  operator()(lanes_t<G> g, T v0, Ts... vs) const noexcept
  requires(T::size() >= G)
  {
    return EVE_DISPATCH_CALL(g, v0, vs...);
  }

  EVE_CALLABLE_OBJECT(deinterleave_groups_t, deinterleave_groups_);
};

inline constexpr auto deinterleave_groups = functor<deinterleave_groups_t>;
}

#include <eve/detail/function/simd/common/deinterleave_groups.hpp>
