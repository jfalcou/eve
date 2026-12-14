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

EVE_NAMESPACE
{
  template<typename T>
  struct as_arithmetic
  {
    using type = T;
  };

  template<>
  struct as_arithmetic<bool>
  {
    using type = bool;
  };

  template<typename T>
  struct as_arithmetic<logical<T>>
  {
    using type = T;
  };

  template<typename T>
  using as_arithmetic_t = typename as_arithmetic<T>::type;
}
