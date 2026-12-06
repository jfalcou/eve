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

  // instance concept
  template <typename T, template <typename ...> class Templ>
  struct instance_of_impl : std::false_type {};

  template <typename ...Args, template <typename ...> class Templ>
  struct instance_of_impl<Templ<Args...>, Templ> : std::true_type {};

  template <typename T, template <typename ...> class Templ>
  concept instance_of = instance_of_impl<std::remove_cvref_t<T>, Templ>::value;

  // one_of concept
  template<typename T, typename... Ts>
  concept one_of = (std::same_as<T,Ts> || ... || false);

  template <bool>
  struct conditional_impl_ {
      template <typename T, typename U>
      using type = U;
  };

  template <>
  struct conditional_impl_<true> {
      template <typename T, typename U>
      using type = T;
  };

  template <bool test, typename T, typename U>
  using conditional_t = conditional_impl_<test>:: template type<T, U>;
}
