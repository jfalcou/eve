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

    // Scalar-leading case
    // Size contribution of an argument relative to the leading scalar T0:
    //    >0 : a SIMD argument, contributing its total byte size (alignment)
    //     0 : a scalar argument with the same size as T0 (compatible, skipped)
    //    -1 : any other argument (invalid bitwise mix)
    template<typename T0, typename T>
    inline constexpr std::ptrdiff_t bit_size_code = -1;

    template<value T0, simd_value T>
    inline constexpr std::ptrdiff_t bit_size_code<T0,T> = T::alignment();

    template<value T0, scalar_value T>
    inline constexpr std::ptrdiff_t bit_size_code<T0,T> = sizeof(T0) == sizeof(T) ? 0 : -1;

    // Common total size of the pack: the maximum of the size codes, or 0 when no
    // SIMD argument is present (all-scalar case).
    template<typename T0, typename... Ts>
    inline constexpr std::ptrdiff_t max_bit_size = (std::max)({ std::ptrdiff_t{0}, bit_size_code<T0,Ts>... });

    // A pack is a valid bitwise mix when no argument is mismatched and each argument
    // is either skipped (scalar of T0's size, code 0) or matches the common size.
    template<typename T0, typename... Ts>
    inline constexpr bool bit_size_valid =
        !((bit_size_code<T0,Ts> == -1) || ...)
     && (((bit_size_code<T0,Ts> == 0) || (bit_size_code<T0,Ts> == max_bit_size<T0,Ts...>)) && ...);
  }

  template<typename... Ts>
  struct bit_value;

  template<scalar_value T0, value... Ts>
  requires( _::bit_size_valid<T0,Ts...> )
  struct bit_value<T0,Ts...>
  {
    // Size of the common register in bytes: the largest SIMD argument, or the size of
    // T0 itself in the all-scalar case (the latter only feeds the untaken branch and
    // must stay a valid width).
    static constexpr std::ptrdiff_t size = _::max_bit_size<T0,Ts...> == 0 ? sizeof(T0)
                                                                          : _::max_bit_size<T0,Ts...>;

    using type = _::conditional_t< _::max_bit_size<T0,Ts...> == 0
                                  , T0
                                  , as_wide_t<T0, size / sizeof(T0)>
                                  >;
  };

  template<simd_value T0, value... Ts>
  requires( (_::bit_compatibility<T0,Ts>) && ... )
  struct bit_value<T0,Ts...>
  {
    using type = T0;
  };

  template<typename... Ts>
  using bit_value_t = typename bit_value<Ts...>::type;

  template<typename... Ts>
  concept supports_bitwise_call = requires { typename bit_value<Ts...>::type; };
}
