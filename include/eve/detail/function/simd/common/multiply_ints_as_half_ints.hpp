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
#include <eve/module/core/regular/bit_cast.hpp>
#include <eve/traits/as_integer.hpp>

EVE_NAMESPACE::_
{
  //================================================================================================
  // Product of 64 bits integers for targets without an instruction for it.
  // mul_low(x, y) is the 64 bits product of the lower 32 bits of each lane of x and y, as unsigned
  // integers; it has to ignore the upper 32 bits.
  // With a = ah*2^32 + al and b = bh*2^32 + bl, the lower half of a*b is
  // al*bl + (ah*bl + al*bh)*2^32, whatever the signedness.
  //================================================================================================
  template<integral_scalar_value T, width_type N, typename MulLow>
  EVE_ABI constexpr wide<T, N>
  multiply_ints_as_half_ints(wide<T, N> a, wide<T, N> b, MulLow mul_low) noexcept
  requires(sizeof(T) == 8)
  {
    using u_t = as_integer_t<wide<T, N>, unsigned>;

    // unsigned, as there is no arithmetic shift of 64 bits integers before AVX512
    auto const ua    = bit_cast(a, as<u_t>{});
    auto const ub    = bit_cast(b, as<u_t>{});
    u_t const  cross = mul_low(ua >> 32, ub) + mul_low(ua, ub >> 32);
    return bit_cast(mul_low(ua, ub) + (cross << 32), as<wide<T, N>>{});
  }
}
