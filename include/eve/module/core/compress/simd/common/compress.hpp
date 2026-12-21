//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/compress/detail/compress_using_masks.hpp>

EVE_NAMESPACE::_
{

template<callable_options O, typename T, typename U, width_type N>
auto
compress_(EVE_REQUIRES(cpu_), O const& opts, wide<T, N> v, logical<wide<U, N>> mask) noexcept
{
  return compress_using_masks[opts[condition_key]](v, mask);
}

template<typename L> struct compress_bits_to_logical
{
  template<typename T, width_type N>
  auto operator()(kumi::tuple<wide<T, N>, std::ptrdiff_t> bits_offset)
  {
    auto [bits, offset] = bits_offset;

    eve::as_wide_t<eve::element_type_t<L>, N> r;

    if constexpr( abi_t<T, N>::is_wide_logical ) r = bit_cast(bits, as(r));
    else r = bit_cast(to_logical(bits), as(r));

    return kumi::tuple {r, offset};
  }
};

template<callable_options O, logical_simd_value T, logical_simd_value L>
auto
compress_(EVE_REQUIRES(cpu_), O const& opts, T v, L mask) noexcept
{
  auto compressed = compress[opts[condition_key]](v.bits(), mask);
  return kumi::map(compress_bits_to_logical<T> {}, compressed);
}
}
