//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/utility/as.hpp>
#include <eve/concept/value.hpp>
#include <eve/detail/category.hpp>
#include <eve/detail/function/bit_cast.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/detail/intrinsic_wrappers/riscv/rvv_utils.hpp>

EVE_NAMESPACE::_
{

template<value In, scalar_value Out>
 auto
convert_impl(EVE_REQUIRES(rvv_), logical<In> v, as<logical<Out>>) noexcept
requires rvv_abi<typename In::abi_type>
{
  using out_t = as_wide_t<logical<Out>, width_v<In>>;
  return simd_cast(v, as<out_t> {});
}

}
