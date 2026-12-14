//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/config.hpp>
#include <eve/detail/abi.hpp>

#include <concepts>
#include <type_traits>

EVE_NAMESPACE
{
  namespace _
  {
    //================================================================================================
    //================================================================================================
    template<typename F, typename...Args>
    concept directly_callable = requires(F&& f, Args&&... args)
    {
      EVE_FWD(f)(EVE_FWD(args)...);
    };

    template<typename F, typename...Args>
    concept nothrow_directly_callable = directly_callable<F, Args...> && requires(F&& f, Args&&... args)
    {
      { EVE_FWD(f)(EVE_FWD(args)...) } noexcept;
    };

    template<typename F, typename...Args>
    using callable_result_t = decltype(EVE_FWD(std::declval<F>())(EVE_FWD(std::declval<Args>())...));

    //================================================================================================
    //================================================================================================
    template<typename T>
    inline constexpr bool is_reference_wrapper_v =
      !std::is_same_v<std::decay_t<typename std::unwrap_reference<T&&>::type>,
                      typename std::unwrap_ref_decay<T&&>::type>;

    //================================================================================================
    //================================================================================================
    template<bool, bool, bool> struct invoke_fn;

    template<>
    struct invoke_fn<false, true, false>
    {
      template<typename Ptr, typename T>
      EVE_ABI constexpr auto operator()(Ptr p, T&& t) const noexcept
        -> decltype((EVE_FWD(t).*p))
      {
        return (EVE_FWD(t).*p);
      }
    };

    template<>
    struct invoke_fn<false, false, true>
    {
      template<typename Ptr, typename T>
      EVE_ABI constexpr auto operator()(Ptr p, T t) const noexcept
        -> decltype((t.get().*p))
      {
        return (t.get().*p);
      }
    };

    template<>
    struct invoke_fn<false, false, false>
    {
      template<typename Ptr, typename T>
      EVE_ABI constexpr auto operator()(Ptr p, T&& t) const noexcept
        -> decltype(((*EVE_FWD(t)).*p))
      {
        return ((*EVE_FWD(t)).*p);
      }
    };

    template<>
    struct invoke_fn<true, true, false>
    {
      template<typename Ptr, typename T, typename... Args>
      EVE_ABI constexpr auto operator()(Ptr p, T&& t, Args&&... args) const
        -> decltype((EVE_FWD(t).*p)(EVE_FWD(args)...))
      {
        return (EVE_FWD(t).*p)(EVE_FWD(args)...);
      }
    };

    template<>
    struct invoke_fn<true, false, true>
    {
      template<typename Ptr, typename T, typename... Args>
      EVE_ABI constexpr auto operator()(Ptr p, T t, Args&&... args) const
        -> decltype((t.get().*p)(EVE_FWD(args)...))
      {
        return (t.get().*p)(EVE_FWD(args)...);
      }
    };

    template<>
    struct invoke_fn<true, false, false>
    {
      template<typename Ptr, typename T, typename... Args>
      EVE_ABI constexpr auto operator()(Ptr p, T&& t, Args&&... args) const
        -> decltype(((*EVE_FWD(t)).*p)(EVE_FWD(args)...))
      {
        return ((*EVE_FWD(t)).*p)(EVE_FWD(args)...);
      }
    };

    template<typename Mbr, typename Class, typename T>
    using invoke_fn_t = invoke_fn<std::is_function_v<Mbr>,
                                  std::is_base_of_v<Class, std::remove_reference_t<T>>,
                                  is_reference_wrapper_v<std::remove_reference_t<T>>>;

    struct invoke_t
    {
      template<typename F, typename... Args>
        requires directly_callable<F, Args...>
      EVE_ABI constexpr auto operator()(F&& f, Args&&... args) const
        noexcept(nothrow_directly_callable<F, Args...>) -> callable_result_t<F, Args...>
      {
        return EVE_FWD(f)(EVE_FWD(args)...);
      }

      template<typename Mbr, typename Class, typename T, typename... Args>
        requires directly_callable<invoke_fn_t<Mbr, Class, T>, Mbr Class::*, T, Args...>
      EVE_ABI constexpr auto operator()(Mbr Class::* p, T&& t, Args&&... args) const
        noexcept(nothrow_directly_callable<invoke_fn_t<Mbr, Class, T>, Mbr Class::*, T, Args...>)
          -> callable_result_t<invoke_fn_t<Mbr, Class, T>, Mbr Class::*, T, Args...>
      {
        return invoke_fn_t<Mbr, Class, T>()(p, EVE_FWD(t), EVE_FWD(args)...);
      }
    };

    inline constexpr invoke_t invoke{};
  }
}
