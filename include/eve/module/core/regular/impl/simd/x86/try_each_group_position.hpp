//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/regular/shuffle_v2.hpp>

EVE_NAMESPACE::_
{

constexpr auto try_each_group_rotate_halfs_pattern = [](int i, int size)
{
  int half = size / 2;
  return (i >= half) * half + (i + 1) % half;
};

template<arithmetic_scalar_value T, width_type N, std::ptrdiff_t G, callable_options O>
 auto
try_each_group_position_(EVE_REQUIRES(avx2_), O const&, wide<T, N> x, eve::lanes_t<G>) noexcept
requires std::same_as<abi_t<T, N>, x86_256_> && (G < N / 2)
{
  auto x_1 = shuffle_l<2>(x, lanes<G>, try_each_group_rotate_halfs_pattern);

  return kumi::cat(try_each_group_position(x, eve::lanes<G * 2>),
                   try_each_group_position(x_1, eve::lanes<G * 2>));
}

}
