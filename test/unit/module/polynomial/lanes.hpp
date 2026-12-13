//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#pragma once
#include "test.hpp"

#include <algorithm>
#include <cstddef>

namespace eve::test
{
  //! Generates the data of 32 lanes and repeats it on the wider registers
  template<typename G> struct repeat_lanes
  {
    constexpr explicit repeat_lanes(G g)
        : generator(g)
    {
    }

    auto operator()(auto type, std::ptrdiff_t i, std::ptrdiff_t size, auto... others) const
    {
      return generator(type, i % 32, std::min(size, std::ptrdiff_t(32)), others...);
    }

    G generator;
  };
}
