//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/abi.hpp>
#include <eve/detail/concepts.hpp>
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
  // Tuple free apply over an index sequence. One function that knows how to
  // recurse in itself: without a sequence it builds the full one and recurses,
  // same idiom as unroll.
  template<std::size_t Count, typename Func, std::size_t... I>
  constexpr decltype(auto) apply(Func &&f, std::index_sequence<I...> = {})
  {
    if constexpr( sizeof...(I) != Count ) return apply<Count>(EVE_FWD(f), std::make_index_sequence<Count>{});
    else                                  return EVE_FWD(f)(std::integral_constant<std::size_t, I>{}...);
  }

  // Tuple free, index-based transform: evaluates f once per index, rolls the
  // per-index results into a pack and hands them to build. `apply` passes one
  // index at a time; transform produces all the results at once and lets the
  // builder form the output.
  template<typename Func, typename Build, std::size_t... I>
  constexpr decltype(auto) transform(Func &&f, Build &&build, std::index_sequence<I...>)
  {
    return EVE_FWD(build)(EVE_FWD(f)(std::integral_constant<std::size_t, I>{})...);
  }

  // Tuple free transform, count-based convenience
  template<std::size_t N, typename Func, typename Build>
  constexpr decltype(auto) transform(Func &&f, Build &&build)
  {
    return transform(EVE_FWD(f), EVE_FWD(build), std::make_index_sequence<N>{});
  }

  // Reusable unrolled loop: calls f once per index, in index order.
  // Folds the successive calls with ',' when f returns void and with '&&'
  // (which short-circuits) otherwise.
  template<std::size_t N, typename Func, std::size_t... I>
   requires( (std::is_invocable_v<Func&, std::integral_constant<std::size_t, I>> && ...) )
  constexpr auto unroll(Func f, std::index_sequence<I...> = {})
  noexcept( (std::is_nothrow_invocable_v<Func&, std::integral_constant<std::size_t, I>> && ...) )
  {
    if constexpr( sizeof...(I) != N ) return unroll<N>(f, std::make_index_sequence<N>{});
    else
    {
      using result_t = std::invoke_result_t<Func&, std::integral_constant<std::size_t, 0>>;
      if constexpr( std::is_void_v<result_t> )
        return ((f(std::integral_constant<std::size_t, I>{})), ...);
      else
        return ((f(std::integral_constant<std::size_t, I>{})) && ...);
    }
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
