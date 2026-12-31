//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/utility/as_wides.hpp>
#include <eve/detail/validate_mask.hpp>
#include <eve/forward.hpp>
#include <eve/module/core/regular/simd_cast.hpp>
#include <eve/module/core/regular/bit_cast.hpp>
#include <eve/module/core/constant/zero.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, typename T, typename U>
   constexpr bit_value_t<T, U> bit_or_(EVE_REQUIRES(cpu_), O const&, T a, U b) noexcept
  {
    if constexpr (simd_value<T>)
    {
      // assume T != U
      if constexpr (simd_value<U>) return bit_or(a, bit_cast(b, as<T>{}));
      else                         return bit_or(a, T{ bit_cast(b, as<element_type_t<T>>{}) });
    }
    else if constexpr (simd_value<U>)
    {
      // T scalar, U simd, in this case we know that sizeof(T) == sizeof(U::value_type)
      return bit_or(bit_cast(b, as<wide<T, U::size()>>{}), a);
    }
    else
    {
      // both scalar, maybe floating, roundtrip to integer
      using i_t = as_integer_t<T, unsigned>;
      return bit_cast(static_cast<i_t>(bit_cast(a, as<i_t>{}) | bit_cast(b, as<i_t>{})), as(a));
    }
  }

  //================================================================================================
  // N parameters
  //================================================================================================
  template<typename T0, typename T1, typename... Ts, callable_options O>
   constexpr bit_value_t<T0, T1, Ts...>
  bit_or_(EVE_REQUIRES(cpu_), O const&, T0 a0, T1 a1, Ts... args) noexcept
  {
    using r_t = bit_value_t<T0, T1, Ts...>;

    if constexpr(scalar_value<r_t> && (sizeof...(Ts)+2 >= expected_width_v<element_type_t<r_t>>))
    {
      auto head = eve::as_wides(eve::zero(as<r_t>{}),
                                bit_cast(a0, as<r_t>{}),
                                bit_cast(a1, as<r_t>{}),
                                bit_cast(args, as<r_t>{})...);

      if constexpr(kumi::size_v<decltype(head)> == 1)
        return _::call_butterfly_reduction(get<0>(head), bit_or).get(0);
      else
        return _::call_butterfly_reduction(bit_or(head), bit_or).get(0);
    }
    else
    {
      auto that = bit_or(a0, a1);
      ((that = bit_or(that, args)), ...);
      return that;
    }
  }
}
