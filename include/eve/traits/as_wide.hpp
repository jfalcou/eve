//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/deps/kumi.hpp>
#include <eve/detail/wide_forward.hpp>
#include <eve/detail/traits.hpp>
#include <eve/utility/as.hpp>

EVE_NAMESPACE
{
  namespace _
  {
    template<typename Type, width_type Width = expected_width_v<Type>>
    extern undefined as_wide;

    template<arithmetic_scalar_value Type, width_type Width>
    extern eve::wide<Type, Width> as_wide<Type, Width>;

    template<typename Type, width_type N, width_type Width>
    extern eve::wide<Type, Width> as_wide<eve::wide<Type, N>, Width>;

    template<typename T, width_type Width>
    extern eve::logical<decltype(_::as_wide<T, Width>)> as_wide<eve::logical<T>, Width>;

    template<typename, typename>
    extern undefined as_wide_as;

    template<value T, typename U>
    extern T as_wide_as<T, U>;

    template<scalar_value T, simd_value U>
    extern decltype(_::as_wide<T, width_v<U>>) as_wide_as<T, U>;
  }

  template<typename Type, width_type Width = expected_width_v<Type>>
  using as_wide_t = decltype(_::as_wide<Type, Width>);

  template<typename T, typename U>
  using as_wide_as_t = decltype(_::as_wide_as<std::remove_cvref_t<T>, std::remove_cvref_t<U>>);
}
