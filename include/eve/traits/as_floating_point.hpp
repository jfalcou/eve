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
#include <eve/traits/translation.hpp>
#include <eve/traits/as_integer.hpp>

EVE_NAMESPACE
{
  template<typename T>
  struct  as_floating_point
        : _::make_floating_point<(sizeof(T) <= 2) ? 2: sizeof(T)>
  {};

  template<>
  struct as_floating_point<short>
  {
    using type =  eve::float16_t;
  };

  template<>
  struct as_floating_point<unsigned short>
  {
    using type = eve::float16_t;
  };

  template<typename T, width_type N>
  struct as_floating_point<wide<T,N>>
  {
    using type = wide<typename as_floating_point<T>::type, N>;
  };

  template<typename T>
  struct as_floating_point<logical<T>>
  {
    using type = logical< typename as_floating_point<T>::type >;
  };

  template<typename T>
  using as_floating_point_t = typename as_floating_point<T>::type;
}
