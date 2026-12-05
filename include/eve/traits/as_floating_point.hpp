//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/meta.hpp>
#include <eve/detail/wide_forward.hpp>
#include <eve/detail/traits.hpp>
#include <eve/traits/as_integer.hpp>
#include <eve/traits/translation.hpp>

EVE_NAMESPACE
{
  namespace _
  {
    // Selection of a floating point type, exposed as extern variable traits (read them through
    // `decltype`). The variables are not usable as values.
    template<std::size_t, typename...> extern undefined sized_floating_point;

    // Raw-size table (former make_floating_point<Size>).
    template<typename... Ts> extern eve::float16_t  sized_floating_point<2, Ts...>;
    template<typename... Ts> extern float           sized_floating_point<4, Ts...>;
    template<typename... Ts> extern double          sized_floating_point<8, Ts...>;

    // Type dispatcher over the same table: scalar, wide and logical shapes.
    // 16-bit floats keep their 2-byte storage, hence the (sizeof(T) <= 2) ? 2 rule.
    template<typename T>
    extern undefined as_floating_point;

    template<arithmetic_scalar_value T>
    extern decltype(sized_floating_point<(sizeof(T) <= 2) ? 2 : sizeof(T)>) as_floating_point<T>;

    template<typename T, width_type N>
    extern wide<decltype(as_floating_point<T>), N> as_floating_point<wide<T,N>>;

    template<typename T>
    extern logical<decltype(as_floating_point<T>)> as_floating_point<logical<T>>;
  }

  // User-facing API: the floating point type of a given size, read through `decltype`.
  template<std::size_t Size>
  using make_floating_point_t = decltype(_::sized_floating_point<Size>);

  template<typename T>
  using as_floating_point_t = decltype(_::as_floating_point<T>);
}
