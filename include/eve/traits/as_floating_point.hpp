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

#include <type_traits>

EVE_NAMESPACE::_
{
  template<std::size_t, typename...> extern undefined sized_floating_point;

  template<typename... Ts> extern eve::float16_t  sized_floating_point<2, Ts...>;
  template<typename... Ts> extern float           sized_floating_point<4, Ts...>;
  template<typename... Ts> extern double          sized_floating_point<8, Ts...>;

  template<typename T>
  extern std::type_identity<decltype(sized_floating_point<(sizeof(T) <= 2) ? 2 : sizeof(T)>)> as_floating_point;

  template<typename T>
  using as_floating_point_type = typename decltype(as_floating_point<T>)::type;

  template<typename T, width_type N>
  extern std::type_identity<wide<as_floating_point_type<T>, N>> as_floating_point<wide<T,N>>;

  template<typename T>
  extern std::type_identity<logical<as_floating_point_type<T>>> as_floating_point<logical<T>>;

  template<std::size_t Size>
  using make_floating_point_t = decltype(sized_floating_point<Size>);
}

EVE_NAMESPACE
{
  template<typename T>
  requires( !std::same_as<_::as_floating_point_type<T>, _::undefined> )
  using as_floating_point_t = _::as_floating_point_type<T>;
}
