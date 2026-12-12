//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/wide_forward.hpp>
#include <eve/traits/translation.hpp>
#include <eve/deps/kumi.hpp>

EVE_NAMESPACE
{
  // forward declare common_logical
  template<typename... Ts>
  struct common_logical;

  namespace _
  {
    // Primary. The trailing pack lets rows pin their first argument (e.g.
    // `as_logical<bool, Ts...>`) so selection is a pure pattern match, never a
    // requires-constraint evaluation.
    template<typename T, typename... Ts>
    extern logical<T> as_logical;

    template<typename... Ts>
    extern bool as_logical<bool, Ts...>;

    template<typename T>
    extern logical<T> as_logical<logical<T>>;

    template<has_plain_translation T>
    extern decltype(as_logical<translate_t<T>>) as_logical<T>;

    // Scalar product types (and types that decompose into a kumi tuple) map to a common
    // logical built from their elements. Translating types are handled by the
    // has_plain_translation specialization above.
    template<eve::product_type T>
    extern typename kumi::apply_traits<common_logical, T>::type as_logical<T>;
  }

  template<typename T>
  using as_logical_t = decltype(_::as_logical<T>);
}
