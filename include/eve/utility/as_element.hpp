//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/utility/as.hpp>
#include <eve/traits/element_type.hpp>
#include <eve/traits/as_integer.hpp>
#include <eve/traits/as_floating_point.hpp>

EVE_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_traits
  //! @{
  //! @struct as_element
  //! @brief Lightweight type-wrapper over element type
  //!
  //! **Required header:** `#include <eve/utility/as_element.hpp>`
  //!
  //! eve::as_element<T> is a short-cut for eve::as<eve::element_type_t<T>> designed to work with
  //! automatic type deduction.
  //!
  //! @tparam T Type to wrap
  //!
  //! @}
  //================================================================================================
  template<typename T>
  struct as_element : as<element_type_t<T>>
  {
    constexpr as_element()          noexcept {}
    explicit constexpr as_element(T const&)  noexcept {}
  };

  template <typename T> using int_from        = as_element<as_integer_t<T, signed>>;
  template <typename T> using uint_from       = as_element<as_integer_t<T, unsigned>>;
  template <typename T> using floating_from   = as_element<as_floating_point_t<T>>;
}
