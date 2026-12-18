//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/abi.hpp>

#include <concepts>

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
}
