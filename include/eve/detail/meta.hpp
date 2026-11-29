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

EVE_NAMESPACE::_
{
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
}
