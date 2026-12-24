//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/abi.hpp>
#include <eve/detail/intrinsic_wrappers/builtin_shufflevector.hpp>
#include <eve/traits/product_type.hpp>

EVE_NAMESPACE::_
{
  template<callable_options O, scalar_value T, width_type N>
  auto interleave_(EVE_REQUIRES(simd128_), O const&, wide<T, N> v0, wide<T, N> v1) noexcept
    requires (N > 1) && wasm_abi<abi_t<T, N>>
  {
    using type = wide<T, N>;

    constexpr std::ptrdiff_t card = wasm_128_::bytes / sizeof(T);
    constexpr auto lower = [](std::ptrdiff_t i) { return i < N ? i / 2 + (i % 2) * card : -1; };
    constexpr auto upper = [](std::ptrdiff_t i) { return i < N ? (i + N) / 2 + (i % 2) * card : -1; };

    return kumi::make_tuple(type(builtin_shufflevector<lower>(v0.storage(), v1.storage())),
                            type(builtin_shufflevector<upper>(v0.storage(), v1.storage())));
  }
}
