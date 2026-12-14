//======================================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//======================================================================================================================
#pragma once

#include <eve/utility/overload/impl/callable.hpp>
#include <eve/detail/validate_mask.hpp>

EVE_NAMESPACE
{
  namespace _
  {
    template< template<typename> class Func
    , typename OptionsValues
    , typename... Options
    >
    struct conditional_callable_impl : eve::callable<Func, OptionsValues, Options...>
    {
      using func_t =  Func<OptionsValues>;

      template<callable_options O, typename T, typename... Ts>
      constexpr  auto behavior(auto arch, O const& opts, T x0, Ts... xs) const
      {
        return func_t::deferred_call(arch, opts, x0, xs...);
      }
    };
  }

  template< template<typename> class Func
  , typename OptionsValues
  , typename... Options
  >
  struct relative_conditional_callable : _::conditional_callable_impl<Func, OptionsValues, relative_conditional_option, Options...>
  {
    using base_t = _::conditional_callable_impl<Func, OptionsValues, relative_conditional_option, Options...>;

    template<callable_options O, typename T, typename... Ts>
    EVE_ABI constexpr auto behavior(auto arch, O const& opts, T x0, Ts... xs) const
    {
      return base_t::behavior(arch, opts, x0, xs...);
    }
  };

  template< template<typename> class Func
  , typename OptionsValues
  , typename... Options
  >
  struct relative_conditional_advance_callable : _::conditional_callable_impl<Func, OptionsValues, relative_conditional_advance_option, Options...>
  {
    using base_t = _::conditional_callable_impl<Func, OptionsValues, relative_conditional_advance_option, Options...>;

    template<callable_options O, typename T, typename... Ts>
    EVE_ABI constexpr auto behavior(auto arch, O const& opts, T x0, Ts... xs) const
    {
      return base_t::behavior(arch, opts, x0, xs...);
    }
  };

  template< template<typename> class Func
  , typename OptionsValues
  , typename... Options
  >
  struct conditional_callable : _::conditional_callable_impl<Func, OptionsValues, conditional_option, relative_conditional_option, Options...>
  {
    using base_t = _::conditional_callable_impl<Func, OptionsValues, conditional_option, relative_conditional_option, Options...>;

    template<callable_options O, typename T, typename... Ts>
    EVE_ABI constexpr auto behavior(auto arch, O const& opts, T x0, Ts... xs) const
    {
      return base_t::behavior(arch, opts, x0, xs...);
    }
  };
}
