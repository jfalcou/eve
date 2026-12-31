//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/wide_forward.hpp>
#include <eve/traits/translation.hpp>
#include <eve/deps/kumi.hpp>

#include <type_traits>

EVE_NAMESPACE
{
  // forward declare common_logical
  template<typename... Ts>
  struct common_logical;
}

EVE_NAMESPACE::_
{
  template<typename T, typename... Ts>
  extern std::type_identity<logical<T>> as_logical;

  template<typename... Ts>
  extern std::type_identity<bool> as_logical<bool, Ts...>;

  template<typename T>
  extern std::type_identity<logical<T>> as_logical<logical<T>>;

  template<has_plain_translation T>
  extern decltype(as_logical<translate_t<T>>) as_logical<T>;

  template<eve::product_type T>
  extern kumi::apply_traits<common_logical, T> as_logical<T>;
}

EVE_NAMESPACE
{
  template<typename T>
  using as_logical_t = typename decltype(_::as_logical<T>)::type;
}
