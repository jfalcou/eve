//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <concepts>
#include <type_traits>

namespace eve
{
  // instance concept
  template <typename T, template <typename ...> class Templ>
  struct instance_of_impl : std::false_type {};

  template <typename ...Args, template <typename ...> class Templ>
  struct instance_of_impl<Templ<Args...>, Templ> : std::true_type {};

  template <typename T, template <typename ...> class Templ>
  concept instance_of = instance_of_impl<std::remove_cvref_t<T>, Templ>::value;

  template<typename T, typename... Ts>
  concept one_of = (std::same_as<T,Ts> || ... || false);

  template<typename T, typename... Ts>
  concept all_the_same =  (std::same_as<T,Ts> && ... && true);

  // A type satisfies callable_object if and only if it is tagged as such manually.
  template<typename T, typename...>
  concept callable_object = requires(T const&) { typename T::callable_tag_type; };
}