//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/config.hpp>

#include <iterator>
#include <type_traits>

EVE_NAMESPACE::_
{
  template<typename R> concept range = requires(R const& r)
  {
    { std::begin(r) };
    { std::end(r)   };
  };

  template<typename R>
  concept has_indexed_get = requires(R const& r)
  {
    { r.get(0) };
  };
}
