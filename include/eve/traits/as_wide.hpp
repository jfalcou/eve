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

#include <type_traits>

EVE_NAMESPACE::_
{
  template<typename Type, width_type Width = expected_width_v<Type>>
  extern std::type_identity<undefined> as_wide;

  template<arithmetic_scalar_value Type, width_type Width>
  extern std::type_identity<eve::wide<Type, Width>> as_wide<Type, Width>;

  template<typename Type, width_type Width>
  using as_wide_type = typename decltype(as_wide<Type, Width>)::type;

  template<typename Type, width_type N, width_type Width>
  extern std::type_identity<eve::wide<Type, Width>> as_wide<eve::wide<Type, N>, Width>;

  template<typename T, width_type Width>
  extern std::type_identity<eve::logical<as_wide_type<T, Width>>> as_wide<eve::logical<T>, Width>;

  template<typename T, typename U>
  extern std::type_identity<T> as_wide_as;

  template<scalar_value T, simd_value U>
  extern decltype(_::as_wide<T, width_v<U>>) as_wide_as<T, U>;

  template<typename T, typename U>
  using as_wide_as_type = typename decltype(as_wide_as<T, U>)::type;
}

EVE_NAMESPACE
{
  template<value Type, width_type Width = expected_width_v<Type>>
  requires( !std::same_as<_::as_wide_type<Type, Width>, _::undefined> )
  using as_wide_t = _::as_wide_type<Type, Width>;

  template<typename T, typename U>
  requires( value<std::remove_cvref_t<T>> )
  using as_wide_as_t = _::as_wide_as_type<std::remove_cvref_t<T>, std::remove_cvref_t<U>>;
}
