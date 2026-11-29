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
#include <eve/detail/implementation.hpp>
#include <eve/utility/overload.hpp>

// compress_using_masks
//
// This is an implementation of compress, using masks

EVE_NAMESPACE
{
  template<typename Options>
  struct compress_using_masks_t : callable<compress_using_masks_t, Options>
  {
    template<typename C, simd_value V, simd_value L>
    EVE_ABI auto operator()(C c, V v, L mask) const noexcept { return EVE_DISPATCH_CALL_NT(c, v, mask); }

    EVE_CALLABLE_OBJECT(compress_using_masks_t, compress_using_masks_);
  };

  inline constexpr auto compress_using_masks = functor<compress_using_masks_t>;
}

// compress_using_masks helpers -------------------------------------

EVE_NAMESPACE
{
  template<typename Options>
  struct compress_using_masks_shuffle_t : callable<compress_using_masks_shuffle_t, Options>
  {
    template<simd_value V>
    EVE_ABI auto operator()(V v, std::ptrdiff_t num) const noexcept { return EVE_DISPATCH_CALL_NT(v, num); }

    EVE_CALLABLE_OBJECT(compress_using_masks_shuffle_t, compress_using_masks_shuffle_);
  };

  inline constexpr auto compress_using_masks_shuffle = functor<compress_using_masks_shuffle_t>;
}

EVE_NAMESPACE
{
  template<typename Options>
  struct compress_using_masks_to_left_t : callable<compress_using_masks_to_left_t, Options>
  {
    template<simd_value V>
    EVE_ABI auto operator()(V v) const noexcept { return EVE_DISPATCH_CALL_NT(v); }

    EVE_CALLABLE_OBJECT(compress_using_masks_to_left_t, compress_using_masks_to_left_);
  };

  inline constexpr auto compress_using_masks_to_left = functor<compress_using_masks_to_left_t>;
}

#include <eve/module/core/compress/detail/simd/common/compress_using_masks.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/compress/detail/simd/x86/compress_using_masks.hpp>
#endif
