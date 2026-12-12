//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/forward.hpp>
#include <eve/arch/spec.hpp>
#include <eve/detail/meta.hpp>
#include <eve/detail/abi.hpp>
#include <eve/concept/conditional.hpp>
#include <eve/concept/value.hpp>

#include <concepts>
#include <type_traits>
#include <utility>
#include <iosfwd>

EVE_NAMESPACE
{
  //================================================================================================
  // decorator definition, detection, combination and application to callables
  //================================================================================================
  struct decorator_ {};
  template<typename ID> concept decorator = std::derived_from<ID,decorator_>;
  template<typename D, typename F> concept specific_decorator = requires(D d, F f)
  {
    { d(f) };
  };

  template<typename Decoration> struct decorated;
  template<typename Decoration, typename... Args>
  struct decorated<Decoration(Args...)> : decorator_
  {
    using base_type = Decoration;

    template<decorator Decorator>
    EVE_ABI constexpr auto operator()(Decorator d) const noexcept
    {
      return Decoration::combine(d);
    }

    template <typename Function>
    struct fwding_lamda
    {
      Function f;

      template <typename... X>
      EVE_ABI constexpr auto operator()(X&&... x) const
      {
        return f(decorated{}, EVE_FWD(x)...);
      }
    };

    template<typename Function>
    EVE_ABI constexpr auto operator()(Function f) const noexcept
    {
      if constexpr( specific_decorator<Decoration,Function> )  return Decoration{}(f);
      else                                          return fwding_lamda<Function>{f};
    }
  };

  namespace _
  {
    //==============================================================================================
    // basic type to support delayed calls
    struct delay_t {};

    //==============================================================================================
    // Extension point for centralizing asserts & static_asserts
    template<typename Tag, typename... Args>
    void check(delay_t const&, Tag const&, Args const&... ) {}

    //==============================================================================================
    // User-facing tag-dispatch helper
    template <typename Tag, typename... Args>
    concept tag_dispatchable = requires(Tag tag, Args... args)
    {
      { tagged_dispatch(tag, EVE_FWD(args)...) };
    };
  }

  //==============================================================================================
  // Traits for foo[cond](...) supports
  template<typename Tag>
  struct supports_conditional : std::true_type
  {};

  //==============================================================================================
  // Traits for optimized conversion support
  template<typename F>
  struct supports_optimized_conversion : std::false_type
  {};
}
