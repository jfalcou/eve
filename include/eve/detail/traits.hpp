//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/config.hpp>
#include <eve/deps/kumi.hpp>

#include <algorithm>
#include <cstddef>
#include <type_traits>
#include <concepts>

// `_` is anchored in the ABI namespace (see <eve/config/abi_namespace.hpp>), and the whole tree
// refers to it as both `_` and `eve::_` interchangeably. Opening it as `EVE_NAMESPACE::_` here —
// with <eve/config.hpp> included first — makes this header self-contained: a plain
// `namespace eve::_` would only merge through inline-namespace transparency, which silently fails
// when this header is parsed before any config header has opened `eve::<abi>::_`.
EVE_NAMESPACE::_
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

  // instance_of: whether T is an instantiation of the class template Templ
  template <typename T, template <typename ...> class Templ>
  inline constexpr bool instance_of_impl = false;

  template <typename ...Args, template <typename ...> class Templ>
  inline constexpr bool instance_of_impl<Templ<Args...>, Templ> = true;

  template <typename T, template <typename ...> class Templ>
  inline constexpr bool instance_of = instance_of_impl<std::remove_cvref_t<T>, Templ>;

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

// `scalar_value` is pulled in late on purpose: including it up front would make this header
// parse `concept/scalar.hpp` (and transitively `traits/translation.hpp`) before the `undefined`
// fallback type is declared above, which those headers rely on.
#include <eve/concept/scalar.hpp>

EVE_NAMESPACE::_
{
  //================================================================================================
  // Replication count of a wide type
  //================================================================================================
  // Number of native registers needed to store a type: 0 for scalars (they are replicated
  // into every register slot), the blob replication for storage-backed aggregated types,
  // 1 otherwise. Detail-only -- deliberately not part of the public API.
  template<typename Type>
  inline constexpr std::size_t replication = 1;

  template<scalar_value Type>
  inline constexpr std::size_t replication<Type> = 0;

  template<typename Type>
  requires( requires { Type::storage_type::replication; } )
  inline constexpr std::size_t replication<Type> = Type::storage_type::replication;

  template<typename Type>
  inline constexpr std::size_t replication_v = replication<Type>;

  template<typename Type>
  requires( !std::same_as<Type, std::remove_cvref_t<Type>> )
  inline constexpr std::size_t replication_v<Type> = replication<std::remove_cvref_t<Type>>;

  // Largest replication count amongst a pack of types. Scalars (replication 0) never win it,
  // they are replicated into every register slot by the skeleton's `aggregate`. `kumi::_::max`
  // is consteval; on an empty pack nothing is maximized over, so the result is 0.
  template<typename... Ts>
  inline constexpr std::size_t max_replication_v = kumi::_::max(replication_v<Ts>...);

  template<>
  inline constexpr std::size_t max_replication_v<> = 0;

  // True if all Ts share a single replication count, scalars (replication 0) excluded as they
  // are replicated into every register.
  template<typename... Ts>
  concept has_same_replication = ((replication_v<Ts> == max_replication_v<Ts...> || replication_v<Ts> == 0) && ...);
}
