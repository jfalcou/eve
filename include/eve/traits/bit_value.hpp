//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/traits/as_wide.hpp>

#include <algorithm>
#include <cstddef>
#include <type_traits>

EVE_NAMESPACE
{
  namespace _
  {
    // SIMD/* drive case
    // Equality of sizeof of type/element_type is enough
    template<typename T0, typename T1>
    inline constexpr bool bit_compatibility = false;

    template<simd_value T0, simd_value T1>
    inline constexpr bool bit_compatibility<T0,T1> = T0::alignment() == T1::alignment();

    template<simd_value T0, scalar_value T1>
    inline constexpr bool bit_compatibility<T0,T1> = sizeof(T1) == sizeof(element_type_t<T0>);

    template<typename T0, typename T>
    inline constexpr std::ptrdiff_t bit_size_code = -1;

    template<value T0, simd_value T>
    inline constexpr std::ptrdiff_t bit_size_code<T0,T> = T::alignment();

    template<value T0, scalar_value T>
    requires( sizeof(T0) == sizeof(T) )
    inline constexpr std::ptrdiff_t bit_size_code<T0,T> = 0;

    template<typename T0, typename... Ts>
    inline constexpr std::ptrdiff_t max_bit_size = (std::max)({ std::ptrdiff_t{0}, bit_size_code<T0,Ts>... });

    template<typename T0, typename... Ts>
    inline constexpr bool bit_size_valid =
        !((bit_size_code<T0,Ts> == -1) || ...)
     && (((bit_size_code<T0,Ts> == 0) || (bit_size_code<T0,Ts> == max_bit_size<T0,Ts...>)) && ...);

    template<typename... Ts>
    extern std::type_identity<undefined> bit_value_type;

    template<scalar_value T0, value... Ts>
    requires( bit_size_valid<T0,Ts...> && max_bit_size<T0,Ts...> == 0 )
    extern std::type_identity<T0> bit_value_type<T0,Ts...>;

    template<scalar_value T0, value... Ts>
    requires( bit_size_valid<T0,Ts...> && max_bit_size<T0,Ts...> != 0 )
    extern decltype(as_wide<T0, max_bit_size<T0,Ts...> / sizeof(T0)>) bit_value_type<T0,Ts...>;

    template<simd_value T0, value... Ts>
    requires( (bit_compatibility<T0,Ts> && ...) )
    extern std::type_identity<T0> bit_value_type<T0,Ts...>;
  }

  template<typename... Ts>
  concept supports_bitwise_call = !std::same_as<typename decltype(_::bit_value_type<Ts...>)::type, _::undefined>;

  template<typename... Ts>
  requires( supports_bitwise_call<Ts...> )
  using bit_value_t = typename decltype(_::bit_value_type<Ts...>)::type;

  template<typename... Ts>
  struct bit_value {};

  template<typename... Ts>
  requires( supports_bitwise_call<Ts...> )
  struct bit_value<Ts...> { using type = bit_value_t<Ts...>; };
}
