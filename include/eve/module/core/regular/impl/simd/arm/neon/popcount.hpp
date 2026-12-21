//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/implementation.hpp>

EVE_NAMESPACE::_
{
  template<unsigned_scalar_value T, width_type N, callable_options O>
   wide<T, N> popcount_(EVE_REQUIRES(neon128_),
                                       O const& o,
                                       wide<T, N> v) noexcept
  requires arm_abi<abi_t<T, N>>
  {
    constexpr auto cat = categorize<wide<T, N>>();

    auto split_it = []<typename U > (U val){
      using t_t = split_down_t<U>;
      auto z =  bit_cast(val, as<t_t>());
      return  popcount(z);
    };

    if      constexpr( cat == category::uint8x8 ) return vcnt_u8(v);
    else if constexpr( cat == category::uint8x16) return vcntq_u8(v);
    else if constexpr( cat == category::uint16x4) return vpaddl_u8(split_it(v));
    else if constexpr( cat == category::uint16x8) return vpaddlq_u8(split_it(v));
    else if constexpr( cat == category::uint32x2) return vpaddl_u16(split_it(v));
    else if constexpr( cat == category::uint32x4) return vpaddlq_u16(split_it(v));
    else if constexpr( cat == category::uint64x1) return vpaddl_u32(split_it(v));
    else if constexpr( cat == category::uint64x2) return vpaddlq_u32(split_it(v));
    else return popcount.behavior(cpu_{}, o, v);

  }
}
