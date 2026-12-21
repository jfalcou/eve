//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/meta.hpp>
#include <eve/detail/wide_forward.hpp>
#include <eve/detail/traits.hpp>
#include <eve/concept/value.hpp>
#include <eve/traits/element_type.hpp>
#include <eve/traits/translation.hpp>

#include <type_traits>

EVE_NAMESPACE
{
  namespace _
  {
    template<typename T>
    extern unsigned integer_sign;

    template<signed_value T>
    extern signed integer_sign<T>;

    template<signed_value T>
    extern decltype(integer_sign<T>) integer_sign<logical<T>>;

    template <typename T>
    using integer_sign_t = decltype(integer_sign<T>);

    template<typename T, typename Sign>
    extern make_integer<sizeof(T), Sign> as_integer;

    template<typename T, typename Sign>
    using as_integer_type = typename decltype(as_integer<T, Sign>)::type;

    template<typename T, width_type N, typename Sign>
    extern std::type_identity<wide<as_integer_type<T, Sign>, N>> as_integer<wide<T,N>, Sign>;

    template<typename T, typename Sign>
    extern std::type_identity<logical<as_integer_type<T, Sign>>> as_integer<logical<T>, Sign>;
  }

  template<typename T, typename Sign = _::integer_sign_t<T>>
  using as_integer_t = _::as_integer_type<T, Sign>;

  template<typename T>
  using as_uinteger_t = _::as_integer_type<T, unsigned>;
}
