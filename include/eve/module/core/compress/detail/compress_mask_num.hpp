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
#include <eve/traits/overload.hpp>

// compress_mask_num[ignore](mask, eve::lanes<G>)
//
// For the explanation see compress_using_masks.hpp
// G is the number of elements in a chunk.

EVE_NAMESPACE::_
{
  template<typename Options>
  struct compress_mask_num_t : callable<compress_mask_num_t, Options, relative_conditional_option>
  {
    template<typename T, width_type N, std::ptrdiff_t G>
    EVE_ABI kumi::array<kumi::tuple<int, std::ptrdiff_t>, N / G>
    operator()(logical<wide<T, N>> mask, lanes_t<G> g) const noexcept
      requires ( G == 4 || G == 8 ) && ( N >= G )
    {
      return EVE_DISPATCH_CALL(mask, g);
    }

    EVE_CALLABLE_OBJECT(compress_mask_num_t, compress_mask_num_);
  };

  /*
   * compress mask num returns the mask number for each chunk + popcount.
   * some ignores are not supported, because they are handled in the main compress_using_masks
   * and are not needed here.
  */
  inline constexpr auto compress_mask_num = functor<compress_mask_num_t>;
}

#include <eve/module/core/compress/detail/simd/common/compress_mask_num.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/compress/detail/simd/x86/compress_mask_num.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/module/core/compress/detail/simd/arm/neon/compress_mask_num.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/module/core/compress/detail/simd/ppc/compress_mask_num.hpp>
#endif
