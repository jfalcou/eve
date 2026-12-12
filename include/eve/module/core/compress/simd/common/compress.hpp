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
compress_(EVE_REQUIRES(cpu_), O const& o, wide<T, N> v, logical<wide<U, N>> mask) noexcept
{
  using C = rbr::result::fetch_t<condition_key, O>;
  auto c  = o[condition_key];

  if constexpr( C::is_complete && !C::is_inverted )
  {
    kumi::tuple cur {v, (std::ptrdiff_t)0};
    return kumi::tuple<decltype(cur)> {cur};
  }
  else return compress_using_masks(c, v, mask);
}

template<typename L> struct compress_bits_to_logical
{
  // unfortunately, we are not consistent with integer types
  template<typename T, width_type N, std::integral I>
  auto operator()(kumi::tuple<wide<T, N>, I> bits_offset)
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
compress_(EVE_REQUIRES(cpu_), O const& o, T v, L mask) noexcept
requires(T::size() == L::size())
{
  auto c = o[condition_key];
  auto compressed = compress[c](v.bits(), mask);
  return kumi::map(compress_bits_to_logical<T> {}, compressed);
}

template<callable_options O, simd_value T, logical_simd_value L>
auto
compress_(EVE_REQUIRES(cpu_), O const&, T, L) noexcept
requires(T::size() == L::size()) && (bundle_abi<T>)
{
  static_assert(!bundle_abi<T>, "FIX: 1647, eve::compress does not support bundle at the moment.");
}
}
