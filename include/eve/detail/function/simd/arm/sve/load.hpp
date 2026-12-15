//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/utility/as.hpp>
#include <eve/concept/vectorizable.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/detail/intrinsic_wrappers/arm/arm_utils.hpp>
#include <eve/detail/intrinsic_wrappers/arm/sve/sve_true.hpp>
#include <eve/module/core/regular/unalign.hpp>

EVE_NAMESPACE::_
{
  template<typename T, width_type N, simd_compatible_ptr<wide<T, N>> Ptr>
  wide<T, N> load_plain(sve_, Ptr p, as<wide<T, N>> tgt) noexcept
    requires sve_abi<abi_t<T, N>>
  {
    return svld1(ignore_none.mask(tgt), arm_ptr_downcast(unalign(p)));
  }

  template<typename T, width_type N>
  wide<T, N> load_masked(sve_, logical<wide<T, N>> m, T const* p, as<wide<T, N>>) noexcept
    requires sve_abi<abi_t<T, N>>
  {
    return svld1(m, arm_ptr_downcast(p));
  }
}
