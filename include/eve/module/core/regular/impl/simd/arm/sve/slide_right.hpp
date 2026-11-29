//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

EVE_NAMESPACE::_
{
template<scalar_value T, width_type N, std::ptrdiff_t Shift, callable_options O>
 auto
slide_right_(EVE_REQUIRES(sve_), O const&, wide<T, N> v, index_t<Shift>) noexcept
requires(Shift > 0 && Shift < N && sve_abi<abi_t<T, N>>)
{
  constexpr auto i = max_native_width_v<T> - Shift;
  return wide<T, N>(svext(eve::zero(as(v)),v,i));
}

template<scalar_value T, width_type N, std::ptrdiff_t Shift, callable_options O>
 auto
slide_right_(EVE_REQUIRES(sve_), O const&, wide<T, N> v, wide<T, N> w, index_t<Shift> s) noexcept
requires(Shift > 0 && Shift < N && sve_abi<abi_t<T, N>>)
{
  if constexpr(N == max_native_width_v<T>)
  {
    constexpr auto i = N - Shift;
    return wide<T, N>(svext(v,w,i));
  }
  else
  {
    return slide_right(eve::combine(v,w),s).slice(upper_);
  }
}

template<scalar_value T, width_type N, std::ptrdiff_t Shift, callable_options O>
 auto
slide_right_(EVE_REQUIRES(sve_), O const&, logical<wide<T, N>> v, index_t<Shift> s) noexcept
requires(Shift > 0 && Shift < N && sve_abi<abi_t<T, N>>)
{
  return to_logical(slide_right(v.mask(),s));
}

template<scalar_value T, width_type N, std::ptrdiff_t Shift, callable_options O>
 auto
slide_right_(EVE_REQUIRES(sve_), O const&, logical<wide<T, N>> v, logical<wide<T, N>> w, index_t<Shift> s) noexcept
requires(Shift > 0 && Shift < N && sve_abi<abi_t<T, N>>)
{
  return to_logical(slide_right(v.mask(),w.mask(),s));
}
}
