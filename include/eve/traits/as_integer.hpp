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

    // Selection of an integer type, exposed as extern variable traits (read them through
    // `decltype`). The variables are not usable as values.
    template<std::size_t, typename...> extern undefined sized_integer;

    // Raw-size table (former make_integer<Size, Sign>).
    template<typename...Ts> extern std::int8_t  sized_integer<1, signed, Ts...>;
    template<typename...Ts> extern std::int16_t sized_integer<2, signed, Ts...>;
    template<typename...Ts> extern std::int32_t sized_integer<4, signed, Ts...>;
    template<typename...Ts> extern std::int64_t sized_integer<8, signed, Ts...>;

    template<typename...Ts> extern std::uint8_t  sized_integer<1, unsigned, Ts...>;
    template<typename...Ts> extern std::uint16_t sized_integer<2, unsigned, Ts...>;
    template<typename...Ts> extern std::uint32_t sized_integer<4, unsigned, Ts...>;
    template<typename...Ts> extern std::uint64_t sized_integer<8, unsigned, Ts...>;

    // Type dispatcher over the same table: scalar, wide and logical shapes.
    template<typename T, typename Sign>
    extern undefined as_integer;

    template<arithmetic_scalar_value T, typename Sign>
    extern decltype(sized_integer<sizeof(T), Sign>) as_integer<T, Sign>;

    template<typename T, width_type N, typename Sign>
    extern wide<decltype(as_integer<T,Sign>), N> as_integer<wide<T,N>, Sign>;

    template<typename T, typename Sign>
    extern logical<decltype(as_integer<T,Sign>)> as_integer<logical<T>, Sign>;
  }

  // User-facing API: the integer type of a given size and sign, read through `decltype`.
  template<std::size_t Size, typename Sign = unsigned>
  using make_integer_t = decltype(_::sized_integer<Size, Sign>);

  template<typename T, typename Sign = _::integer_sign_t<T>>
  using as_integer_t = decltype(_::as_integer<T, Sign>);

  template<typename T>
  using as_uinteger_t = decltype(_::as_integer<T,unsigned>);
}
