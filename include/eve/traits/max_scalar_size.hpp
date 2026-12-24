//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/deps/kumi.hpp>

EVE_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_traits
  //! @{
  //!  @var max_scalar_size_v
  //!
  //!  @tparam T Type to process
  //!
  //!  @brief A meta function for getting a maximum size of scalar.
  //!
  //!         For a product type returns max size of individual fields.
  //!         Otherwise returns sizeof(T)
  //!
  //!   **Required header:** `#include <eve/traits/max_scalar_size.hpp>`,
  //!                        `#include <eve/traits.hpp>`
  //! @}
  //================================================================================================
  template<typename T>
  inline constexpr std::size_t max_scalar_size_v = sizeof(T);
}

EVE_NAMESPACE::_
{
  template<typename... Ts>
  using max_scalar_size_t = std::integral_constant<std::size_t, kumi::_::max(std::size_t{0}, static_cast<std::size_t>(eve::max_scalar_size_v<Ts>)...)>;
}

EVE_NAMESPACE
{
  template <eve::product_type T>
  inline constexpr std::size_t max_scalar_size_v<T> = kumi::apply_traits_t<_::max_scalar_size_t, T>::value;
}
