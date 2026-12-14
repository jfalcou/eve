//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch/width.hpp>
#include <eve/arch/cpu/blob.hpp>
#include <eve/detail/abi.hpp>
#include <eve/deps/kumi.hpp>
#include <eve/arch/abi.hpp>
#include <eve/forward.hpp>
#include <eve/traits/as_wide.hpp>
#include <cstring>
#include <array>
#include <utility>

EVE_NAMESPACE::_
{
  // Type marking the absence of a register for the given type
  template<typename T>
  struct no_register{ static_assert(!std::is_void_v<T>, "[EVE] - Type is not usable in a SIMD register"); };

  template<typename T, width_type N, typename ABI>
  extern no_register<void> as_register;

  template<typename T, width_type N>
  extern std::array<T, N> as_register<T, N, eve::emulated_>;

  template<typename T, width_type N>
  extern _::blob<T, N> as_register<T, N, eve::aggregated_>;

  template<typename T, width_type N, typename ABI>
  extern no_register<void> as_logical_register;

  template<typename T, width_type N>
  extern std::array<logical<T>, N> as_logical_register<T, N, eve::emulated_>;

  template<typename T, width_type N>
  extern _::blob<logical<T>, N> as_logical_register<T, N, eve::aggregated_>;

  //================================================================================================
  // Special case : product_type
  //================================================================================================
  // Turn every element of a product type into a wide of the given width: the result is the
  // kumi::tuple of the widened elements directly (no indirection through a Meta wrapper).
  // Non-product types degrade to a single widened element, mirroring kumi::as_tuple's
  // fallback, so the trait is total and safe to reference in both arms of a conditional.
  template<typename T, width_type N, typename Seq>
  struct apply_as_wide_impl;

  template<typename T, width_type N, std::size_t... I>
  struct apply_as_wide_impl<T, N, std::index_sequence<I...>>
  {
    using type = kumi::tuple<eve::as_wide_t<kumi::element_t<I, T>, N>...>;
  };

  template<typename T, width_type N, bool = eve::product_type<T>>
  struct apply_as_wide;

  template<typename T, width_type N>
  struct apply_as_wide<T, N, true> : apply_as_wide_impl<T, N, std::make_index_sequence<kumi::size_v<T>>>
  {
  };

  template<typename T, width_type N>
  struct apply_as_wide<T, N, false>
  {
    using type = kumi::tuple<eve::as_wide_t<T, N>>;
  };

  template<eve::product_type T, width_type N>
  extern typename _::apply_as_wide<T, N>::type as_register<T, N, eve::bundle_>;
}
