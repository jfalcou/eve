//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/traits/as_wide.hpp>
#include <eve/traits/as_floating_point.hpp>
#include <eve/traits/as_integer.hpp>
#include <eve/traits/element_type.hpp>
#include <eve/module/core/decorator/core.hpp>

#include <concepts>
#include <type_traits>

EVE_NAMESPACE::_
{

  template<typename T>
  extern T down;

  template<typename T> requires std::same_as<T, float>
  extern eve::float16_t down<T>;

  template<typename T> requires std::same_as<T, double>
  extern float down<T>;

  template<std::signed_integral T> requires (sizeof(T) > 1)
  extern make_integer_t<sizeof(T) / 2, signed> down<T>;

  template<std::unsigned_integral T> requires (sizeof(T) > 1)
  extern make_integer_t<sizeof(T) / 2, unsigned> down<T>;

  template<typename T>
  extern T up;

  template<typename T> requires std::same_as<T, float>
  extern double up<T>;

  template<typename T> requires std::same_as<T, float16_t>
  extern float up<T>;

  template<std::signed_integral T> requires (sizeof(T) < 8)
  extern make_integer_t<sizeof(T) * 2, signed> up<T>;

  template<std::unsigned_integral T> requires (sizeof(T) < 8)
  extern make_integer_t<sizeof(T) * 2, unsigned> up<T>;
}

EVE_NAMESPACE
{
  template <value T> using downgrade_t = eve::as_wide_as_t<decltype(_::down<eve::element_type_t<T>>), T>;
  template <value T> using upgrade_t   = eve::as_wide_as_t<decltype(  _::up<eve::element_type_t<T>>), T>;

  template <value T> downgrade_t<T> downgrade(T const & a){return convert(a, as<element_type_t<downgrade_t<T>>>()); }
  template <value T>   upgrade_t<T>   upgrade(T const & a){return convert(a, as<element_type_t<upgrade_t  <T>>>()); }
}

EVE_NAMESPACE::_
{
  template<typename O, typename T, bool = value<T> && O::contains(eve::widen)>
  struct upgrade_if_impl
  {
    using type = T;
  };

  template<typename O, typename T>
  struct upgrade_if_impl<O, T, true>
  {
    using type = upgrade_t<T>;
  };
}

EVE_NAMESPACE
{
  template<typename O, typename T> using upgrade_if_t = typename _::upgrade_if_impl<O, T>::type;
}

EVE_NAMESPACE::_
{
  template<typename T>
  extern std::type_identity<T> split_down;

  template<typename T>
  requires (sizeof(element_type_t<T>) != (integral_value<T> ? 1 : 2))
  extern std::type_identity<eve::wide<downgrade_t<element_type_t<T>>, width_v<T> * 2>> split_down<T>;
}

EVE_NAMESPACE
{
  template <simd_value T>
  using split_down_t = typename decltype(_::split_down<T>)::type;
}
