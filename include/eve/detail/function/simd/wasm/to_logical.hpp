//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch/as_register.hpp>
#include <eve/forward.hpp>
#include <eve/traits/as_logical.hpp>

EVE_NAMESPACE::_
{
  template<typename T, width_type N>
  as_logical_t<wide<T, N>> to_logical(wide<T, N> const& v) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    return v != 0;
  }
}
