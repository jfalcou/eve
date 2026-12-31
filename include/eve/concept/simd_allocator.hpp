//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/config.hpp>

#include <concepts>

EVE_NAMESPACE
{
  template<typename T>
  concept simd_allocator = requires(T& t)
  {
    { t.allocate_aligned(0,1)        } -> std::same_as<void*>;
    { t.deallocate_aligned(nullptr)  };
  };
}
