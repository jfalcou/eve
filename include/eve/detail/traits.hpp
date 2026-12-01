//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <cstddef>
#include <type_traits>
#include <concepts>
#include <utility>

namespace eve::_
{
  // The `undefined` type is used as the fallback value of the lightweight, variable-based type
  // traits. A primary `extern` template variable is declared with this type and the actual trait
  // is materialized through constrained specializations, so that `decltype(trait<T>)` either
  // yields the specialized type or `undefined` when no specialization applies.
  struct undefined;

  //================================================================================================
  //! cv/ref qualifier copying machinery
  //!
  //! Each `id*` struct exposes a `type` alias replaying a given set of cv/ref qualifiers onto
  //! another type. `copy_cvref<From>` is a variable of the `id*` struct matching the qualifiers
  //! of `From`, so `copy_cvref_t<From, To>` yields `To` with `From`'s cv/ref qualifiers applied.
  //================================================================================================
  struct id
  {
    template <typename T>
    using type = T;
  };

  struct id_c
  {
    template <typename T>
    using type = T const;
  };

  struct id_v
  {
    template <typename T>
    using type = T volatile;
  };

  struct id_cv
  {
    template <typename T>
    using type = T const volatile;
  };

  struct id_ref
  {
    template <typename T>
    using type = T &;
  };

  struct id_rref
  {
    template <typename T>
    using type = T &&;
  };

  struct id_cref
  {
    template <typename T>
    using type = T const &;
  };

  struct id_crref
  {
    template <typename T>
    using type = T const &&;
  };

  template <typename>   extern id       copy_cvref;
  template <typename T> extern id_ref   copy_cvref<T &>;
  template <typename T> extern id_rref  copy_cvref<T &&>;
  template <typename T> extern id_c     copy_cvref<T const>;
  template <typename T> extern id_cref  copy_cvref<T const &>;
  template <typename T> extern id_crref copy_cvref<T const &&>;
  template <typename T> extern id_v     copy_cvref<T volatile>;
  template <typename T> extern id_cv    copy_cvref<T const volatile>;

  //! `copy_cvref_t<From, To>` is `To` with the cv/ref qualifiers of `From` applied onto it.
  template<typename From, typename To>
  using copy_cvref_t = decltype(copy_cvref<From>)::template type<To>;

  template <bool>
  struct conditional_ {
      template <typename T, typename>
      using type = T;
  };

  template <>
  struct conditional_<false> {
      template <typename, typename U>
      using type = U;
  };

  template <bool test, typename T, typename U>
  using conditional_t = conditional_<test>::template type<T, U>;

  // The return type of invoking a callable object of type `Func` with the given arguments.
  template<typename Func, typename... Ts>
  using callable_result_t = decltype(std::declval<Func>()(std::declval<Ts>()...));

  // Evaluates to `true` if the callable `Func` supports all the specified options.
  template<typename Func, auto... Opt>
  inline constexpr bool supports_options = requires{ (std::declval<Func>()[Opt], ...); };
}
