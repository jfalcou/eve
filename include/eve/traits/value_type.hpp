//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/range.hpp>
#include <eve/concept/value.hpp>
#include <eve/traits/translation.hpp>
#include <eve/deps/kumi.hpp>

#include <iterator>

#include <type_traits>

EVE_NAMESPACE::_
{
  template<typename>
  extern undefined value_type;

  template<typename T>
  requires( requires { typename T::value_type; } )
  extern typename T::value_type value_type<T>;

  template<std::input_or_output_iterator T>
  requires( !requires { typename T::value_type; } )
  extern typename std::iterator_traits<T>::value_type value_type<T>;

  template<range T>
  requires( !requires { typename T::value_type; } && !std::input_or_output_iterator<T> )
  extern decltype(_::value_type<decltype(std::begin(std::declval<std::add_lvalue_reference_t<T>>()))>) value_type<T>;
}

EVE_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_traits
  //! @{
  //!  @typedef value_type_t
  //!
  //!  @tparam T Type to process
  //!
  //!  @brief A meta function for getting an associated value_type for a relaxed iterator/range.
  //!
  //! value_type_t<T> is computed as follows:
  //!   - If T has begin/end - value_type_t for return type of begin
  //!   - If T is std::iterator -> returns iterator_traits<T>::value_type
  //!   - If T has nested `value_type` -> returns it
  //!   - If T is a product type and all elements have value_type_t defined for them -
  //!   -    kumi::tuple for the individual product types.
  //!   - Otherwise it's undefined.
  //!
  //! @tparam T Type to process
  //!
  //!  **Required header:** `#include <eve/traits.hpp>`
  //! @}
  //================================================================================================

  template<typename T>
  requires(  !value<T>
          && (requires { typename T::value_type; } || std::input_or_output_iterator<T> || _::range<T>)
          )
  using value_type_t = decltype(_::value_type<T>);

  template<typename T>
  requires(!value<T>)
  using translated_value_type_t = translate_t<value_type_t<T>>;
}
