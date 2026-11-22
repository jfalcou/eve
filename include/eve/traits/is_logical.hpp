//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/wide_forward.hpp>

EVE_NAMESPACE
{
  namespace _
  {
    template<typename T>
    inline constexpr bool is_logical = false;

    template<typename T>
    inline constexpr bool is_logical<logical<T>> = true;
  }
}
