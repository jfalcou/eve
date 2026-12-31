//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/remove_garbage.hpp>

EVE_NAMESPACE::_
{
template<scalar_value T, width_type N, std::ptrdiff_t Shift, callable_options O>
 auto
slide_left_(EVE_REQUIRES(sve_), O const&, wide<T, N> v, index_t<Shift>) noexcept
requires(Shift > 0 && Shift < N && sve_abi<abi_t<T, N>>)
{
  return wide<T, N>(svext(remove_garbage(v),eve::zero(as(v)),Shift));
}

template<scalar_value T, width_type N, std::ptrdiff_t Shift, callable_options O>
 auto
slide_left_(EVE_REQUIRES(sve_), O const&, logical<wide<T, N>> v, index_t<Shift> s) noexcept
requires(Shift > 0 && Shift < N && sve_abi<abi_t<T, N>>)
{
  return to_logical(slide_left(v.mask(),s));
}
}
