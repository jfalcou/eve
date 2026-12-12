//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/deps/kumi.hpp>
#include <eve/traits/width.hpp>
#include <eve/concept/vectorized.hpp>

EVE_NAMESPACE
{
  namespace _
  {
    // Largest lane count among all types. Scalar types report a width of 1, so
    // they never impose on the reference width picked for the comparison.
    template<typename... Ts>
    inline constexpr std::size_t max_width_v =
      kumi::_::max(static_cast<std::size_t>(width_v<Ts>)...);

    // bool_constant-backed form so the tuple check can fold over it element by
    // element (a concept-id cannot itself be the operand of a fold expansion).
    template<typename... Ts>
    inline constexpr bool same_lanes_or_scalar_v = sizeof...(Ts) == 1
                                                || ((width_v<Ts> == 1 || width_v<Ts> == _::max_width_v<Ts...>) && ...);

    // Trait form of the above, compatible with kumi::apply_traits_t, so the
    // element pack of a product type is handed over directly (no index machinery).
    template<typename... Ts>
    using same_lanes_or_scalar_t = std::bool_constant<same_lanes_or_scalar_v<Ts...>>;
  }

  //================================================================================================
  //! @addtogroup eve_traits
  //! @{
  //!  @concept same_lanes_or_scalar
  //!
  //!  @tparam Ts Type to process
  //!
  //!  @brief Checks that all types `Ts` are either scalar or share a common number of lanes.
  //!
  //!  **Required header:** `#include <eve/concept/same_lanes.hpp>`
  //! @}
  //================================================================================================
  template<typename... Ts>
  concept same_lanes_or_scalar = _::same_lanes_or_scalar_v<Ts...>;

  //================================================================================================
  //! @addtogroup eve_traits
  //! @{
  //!  @concept same_lanes_or_scalar_tuple
  //!
  //!  @tparam T Product type to process
  //!
  //!  @brief Checks that all types within a product type are either scalar or share a common number of lanes.
  //!
  //!  **Required header:** `#include <eve/concept/same_lanes.hpp>`
  //! @}
  //================================================================================================
  template<typename T>
  concept same_lanes_or_scalar_tuple = eve::empty_product_type<T>
    || kumi::apply_traits_t<_::same_lanes_or_scalar_t, T>::value;

  //================================================================================================
  //! @addtogroup eve_traits
  //! @{
  //!  @concept same_lanes
  //!
  //!  @tparam T0 [SIMD Type](@ref eve::simd_value)  to process.
  //!  @tparam Ts [SIMD Types](@ref eve::simd_value) to process.
  //!
  //!  @brief Checks that all SIMD types `Ts` share a common number of lanes.
  //!
  //!  **Required header:** `#include <eve/concept/same_lanes.hpp>`
  //! @}
  //================================================================================================
  template<typename T0, typename... Ts>
  concept same_lanes = (simd_value<T0> && ... && simd_value<Ts>) && ((width_v<T0> == width_v<Ts>) && ... && true);
}
