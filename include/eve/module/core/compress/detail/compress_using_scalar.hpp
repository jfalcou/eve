//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/module/core/compress/compress_meta.hpp>
#include <eve/module/core/regular/logical_and.hpp>

// compress_using_scalar
//
// This is an implementation of `compress` for when the data or the mask are emulated.

EVE_NAMESPACE::_
{
  template<relative_conditional_expr C, simd_value T, logical_simd_value L>
  compress_result_for<T> compress_using_scalar(C c, T v, L mask) noexcept
  {
    if constexpr( !C::is_complete )
    {
      return compress_using_scalar(ignore_none, v, mask && c.mask(as(mask)));
    }
    else if constexpr( T::size() > compress_len_for<T> )
    {
      auto [l, h]   = v.slice();
      auto [ml, mh] = mask.slice();
      return kumi::cat(compress_using_scalar(c, l, ml), compress_using_scalar(c, h, mh));
    }
    else
    {
      std::ptrdiff_t count = 0;

      for( std::ptrdiff_t i = 0; i != T::size(); ++i )
      {
        if( mask.get(i) ) v.set(count++, v.get(i));
      }

      return {kumi::tuple {v, count}};
    }
  }
}
