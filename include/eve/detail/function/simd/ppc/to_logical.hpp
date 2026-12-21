//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch/as_register.hpp>
#include <eve/traits/as_logical.hpp>
#include <eve/forward.hpp>

EVE_NAMESPACE::_
{
  //================================================================================================
  // Wide to Logical
  //================================================================================================
  template<typename T, width_type N>
  as_logical_t<wide<T, N>> to_logical(wide<T, N> const& v) noexcept
  requires(ppc_abi<abi_t<T, N>>
           && (std::floating_point<T> || sizeof(T) < 8 || current_api >= vsx_2_07))
  {
    return as_logical_t<wide<T,N>>(vec_cmpne(v.storage(), wide<T,N>{0}.storage()));
  }
}
