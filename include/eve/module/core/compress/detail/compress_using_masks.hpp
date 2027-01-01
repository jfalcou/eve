//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/deps/kumi.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/module/core/compress/compress_meta.hpp>
#include <eve/traits/overload.hpp>

// compress_using_masks
// (one of the implementations of compress)
//
// The idea from: https://gist.github.com/aqrit/6e73ca6ff52f72a2b121d584745f89f3#file-despace-cpp-L141
// Was shown to me by: @aqrit
// Stack Overflow discussion: https://chat.stackoverflow.com/rooms/212510/discussion-between-denis-yaroshevskiy-and-peter-cordes
//
// Depending on the number of elements, this is a different algorithm.
//
// 4 elements
// ================
// For 4 elements we do a complete shuffle of the first 3 elements
// The last one element is always written.
//
// Shuffle of 3 elements is 2^3 = 8 - so we store 8 shuffle masks.
//
// Example:
//   mask:            [ false, true, false, false]
//   shuffle we want: [     1,    3,     _,     _]
//   the number of the shuffle is 0100 -> 2
//   count      :     1
//
// 8 elements.
// ==================
// The first thing we do is combine each pair of adjacent elements.
// if_else(m, x, slide_left(x, 1)) would work but we use a cheaper shuffle.
//
// This reduces variativity.
// Last 2 elements are OK to store.
// For all previous pairs we reduce the number of options from 4 to 3.
// [0, 0], [1, 0] and [0, 1], [1, 1].
//
// This means we have 3 * 3 * 3 = 27 options, so we need to store 27 shuffle masks.
// The question is - how do you go from the logical to the shuffle mask number (it's not just top bits).
//
// The easiest way is to do it as a base3 number: each 2 elements are a base 3 digit.
// This is a popcount for 2 elements.
// At the same time we also compute a popcount (not all platforms have an efficient one).
//
// Above 8 elements
// ===================
// We split into chunks of 4/8 elements, depending on the available shuffles.
// Some combinations of splits we can compute together.


EVE_NAMESPACE::_
{
  template<typename Options>
  struct compress_using_masks_t
      : callable<compress_using_masks_t, Options, relative_conditional_option>
  {
    template<typename T, typename U, width_type N>
    EVE_ABI compress_result_for<wide<T, N>>
    operator()(wide<T, N> v, logical<wide<U, N>> mask) const noexcept
    {
      return EVE_DISPATCH_CALL(v, mask);
    }

    EVE_CALLABLE_OBJECT(compress_using_masks_t, compress_using_masks_);
  };

  inline constexpr auto compress_using_masks = functor<compress_using_masks_t>;
}

// compress_using_masks helpers -------------------------------------

EVE_NAMESPACE::_
{
  template<typename Options>
  struct compress_using_masks_shuffle_t : callable<compress_using_masks_shuffle_t, Options>
  {
    template<typename T, width_type N, std::size_t M>
    EVE_ABI kumi::array<wide<T, N / M>, M>
    operator()(wide<T, N> v, kumi::array<int, M> nums) const noexcept
    {
      return EVE_DISPATCH_CALL(v, nums);
    }

    EVE_CALLABLE_OBJECT(compress_using_masks_shuffle_t, compress_using_masks_shuffle_);
  };

  inline constexpr auto compress_using_masks_shuffle = functor<compress_using_masks_shuffle_t>;
}

#include <eve/module/core/compress/detail/simd/common/compress_using_masks.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/compress/detail/simd/x86/compress_using_masks.hpp>
#endif
