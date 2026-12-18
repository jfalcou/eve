//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch/spec.hpp>
#include <eve/detail/overload.hpp>

#include <concepts>

EVE_NAMESPACE::_
{

struct no_matching_shuffle_t
{};
constexpr no_matching_shuffle_t no_matching_shuffle;

template<typename T>
concept matched_shuffle = !std::same_as<no_matching_shuffle_t, std::remove_cvref_t<T>>;

template<typename T>
concept shuffle_user_error = requires(T a) { typename T::is_shuffle_user_error; };

// A shuffle level is tried only when it has an implementation for these arguments on the current
// architecture, hence the check on deferred_call rather than on the call operator.
auto invoke_shuffle(auto sh, auto p, auto g, auto... xs)
{
  if constexpr( requires { decltype(sh)::deferred_call(eve::current_api, sh.options(), p, g, xs...); } )
  {
    return sh(p, g, xs...);
  }
  else return no_matching_shuffle;
}

auto invoke_shuffle_multilevel(auto sh, auto p, auto g, auto... xs)
{
  if constexpr( requires { decltype(sh)::deferred_call(eve::current_api, sh.options(), p, g, xs...); } )
  {
    return sh(p, g, xs...);
  }
  else return kumi::tuple {no_matching_shuffle, eve::index<-1>};
}

}
