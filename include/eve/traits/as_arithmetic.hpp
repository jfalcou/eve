//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/wide_forward.hpp>
#include <eve/detail/traits.hpp>

#include <type_traits>

EVE_NAMESPACE::_
{
  template<typename T>
  extern std::type_identity<T> as_arithmetic;

  template<typename T>
  extern std::type_identity<T> as_arithmetic<logical<T>>;
}

EVE_NAMESPACE
{
  template<typename T>
  using as_arithmetic_t = typename decltype(_::as_arithmetic<T>)::type;
}
