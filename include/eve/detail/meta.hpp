//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/abi.hpp>
#include <eve/detail/traits.hpp>
#include <eve/deps/kumi.hpp>
#include <eve/types/float16.hpp>
#include <eve/utility/as.hpp>

#include <type_traits>
#include <utility>
#include <cstddef>
#include <cstdint>

EVE_NAMESPACE::_
{
  // Types list helper
  template<typename... Types>
  struct types
  {
  };

  // Tuple free apply over an index sequence
  template<std::size_t... I, typename Func>
   constexpr decltype(auto) apply(Func &&f, std::index_sequence<I...>)
  {
    return EVE_FWD(f)(std::integral_constant<std::size_t, I>{}...);
  }

  // Tuple free apply, count-based convenience
  template<std::size_t Count, typename Func>
   constexpr decltype(auto) apply(Func &&f)
  {
    return apply(EVE_FWD(f), std::make_index_sequence<Count>{});
  }

  // Reusable for-loop like meta-function
  template<auto Begin, auto Step, typename Func, decltype(Begin)... I>
   constexpr void for_impl_(std::integer_sequence<decltype(Begin), I...> const&, Func& f)
  {
    ( f(std::integral_constant<decltype(Begin), Begin + I * Step>{}), ...);
  }

  template<auto Begin, auto Step, auto End, typename Func>
   constexpr void for_(Func f)
  {
    for_impl_<Begin, Step>(std::make_integer_sequence<decltype(Begin), (End - Begin + Step - 1) / Step>{}, f);
  }

  // Can't use a lambda because need to force inline
  template <auto Begin, auto Step, decltype(Begin) ... Iter, typename Func>
   constexpr bool for_until_impl_(
    std::integer_sequence<decltype(Begin), Iter...>, Func& f)
  {
    return ( f(std::integral_constant<decltype(Begin), Begin + Iter * Step>{} ) || ...);
  }

  template<auto Begin, auto Step, auto End, typename Func>
   constexpr bool for_until_(Func f)
  {
    return for_until_impl_<Begin, Step>(std::make_integer_sequence<decltype(Begin), (End - Begin + Step - 1) / Step>{}, f);
  }

  // Generate integral types from sign + size
  template<std::size_t Size, typename Sign = unsigned>
  struct make_integer;

  template<>
  struct make_integer<1, signed>
  {
    using type = std::int8_t;
  };
  template<>
  struct make_integer<2, signed>
  {
    using type = std::int16_t;
  };
  template<>
  struct make_integer<4, signed>
  {
    using type = std::int32_t;
  };
  template<>
  struct make_integer<8, signed>
  {
    using type = std::int64_t;
  };
  template<>
  struct make_integer<1, unsigned>
  {
    using type = std::uint8_t;
  };
  template<>
  struct make_integer<2, unsigned>
  {
    using type = std::uint16_t;
  };
  template<>
  struct make_integer<4, unsigned>
  {
    using type = std::uint32_t;
  };
  template<>
  struct make_integer<8, unsigned>
  {
    using type = std::uint64_t;
  };

  template<std::size_t Size, typename Sign = unsigned>
  using make_integer_t = typename make_integer<Size, Sign>::type;
}
