//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch/as_register.hpp>
#include <eve/detail/abi.hpp>
#include <cstddef>
#include <utility>

EVE_NAMESPACE::_
{
  template<auto F, typename Register>
  Register wasm_shuffle_lanes(Register x, Register y) noexcept
  {
    constexpr std::ptrdiff_t card = sizeof(Register) / sizeof(x[0]);
    return [&]<std::size_t... I>(std::index_sequence<I...>)
    {
      return __builtin_shufflevector(x, y, (F(std::ptrdiff_t(I)) < 0 ? -1 : int(F(std::ptrdiff_t(I))))...);
    }(std::make_index_sequence<card> {});
  }
}
