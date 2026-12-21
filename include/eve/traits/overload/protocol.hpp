//======================================================================================================================
//! @file
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//======================================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/traits/as_translation.hpp>
#include <eve/detail/function/bit_cast.hpp>

#include <type_traits>

//======================================================================================================================
//! @addtogroup eve_simd
//! @{
//!   @defgroup eve_extensions Extensions points
//!   @brief Macros, classes and functions designed to extend EVE externally.
//! @}
//======================================================================================================================

EVE_NAMESPACE
{
  //====================================================================================================================
  //! @addtogroup eve_extensions
  //! @{
  //!   @concept callable_object
  //!   @brief **EVE** callable object
  //!
  //!   **Defined in Header**
  //!
  //!   @code
  //!   #include <eve/module/core.hpp>
  //!   @endcode
  //!
  //!   A type `T` satisfies eve::callable_object if and only if it is tagged as such manually.
  //!
  //!   @tparam T  T type for the @callable to check
  //! @}
  //====================================================================================================================
  template<typename T, typename...>
  concept callable_object = requires(T const&) { typename T::callable_tag_type; };


  //====================================================================================================================
  //! @addtogroup eve_extensions
  //! @{
  //!   @var supports_options
  //!   @brief Checks if a callable function supports given options
  //!
  //!   **Defined in Header**
  //!
  //!   @code
  //!   #include <eve/eve.hpp>
  //!   @endcode
  //!
  //!   This template variable evaluates to `true` if the callable `Func` supports all the specified options.
  //!
  //!   @tparam Func  The callable function to check
  //!   @tparam Opt   The options to check for support
  //! @}
  //====================================================================================================================
  template<typename Func, auto... Opt>
  inline constexpr bool supports_options = requires{ (std::declval<Func>()[Opt], ...); };
}

//======================================================================================================================
//! @addtogroup eve_extensions
//! @{
//!   @def   EVE_CALLABLE_OBJECT_FROM
//!   @brief Generate the generic function interface for any EVE-compatible @callable
//!
//!   **Defined in Header**
//!
//!   @code
//!   #include <eve/module/core.hpp>
//!   @endcode
//!
//!   Use inside a @callable definition to generate the required EVE protocol of function's resolution based on type
//!   and architecture information.
//!
//!   @param NS   Namespace in which specialization of the @callable will be found. This namespace must have been
//!               registered via EVE_CALLABLE_NAMESPACE.
//!   @param TYPE Current @callable type
//!   @param NAME Function identifier for overloads. Calls to `NS::NAME` are supposed to succeed.
//!
//!   @see EVE_CALLABLE_OBJECT
//!   @see EVE_CALLABLE_NAMESPACE
//!
//!   @groupheader{Usage}
//!
//!   @ref EVE_CALLABLE_OBJECT_FROM generates the expected code for defining a EVE @callable. EVE @callable are function
//!   object which supports decorators and use an external function to specify its implementation.
//!
//!   @ref EVE_CALLABLE_OBJECT_FROM relies on its enclosing type to provide at least one declaration of a member function
//!   named `call` which represent the expected prototype of the function object, including potential constraints, and
//!   its associated return type. @ref EVE_CALLABLE_OBJECT also relies on the existence of an appropriate number of
//!   function overloads named `NAME` defined in the `NS` namespace. Those function contains the implementation
//!   of the @callable overload for each pre-defined function.
//!
//!   @groupheader{Example}
//!
//!   @godbolt{doc/traits/callable_object_from.cpp}
//! @}
//======================================================================================================================
#define EVE_CALLABLE_OBJECT_FROM(NS,TYPE,NAME)                                                                         \
template<typename... Args>                                                                                             \
EVE_ABI static constexpr auto deferred_call(auto arch, Args&&...args) noexcept                                 \
-> decltype(NAME(NS::adl_helper, arch, EVE_FWD(args)...))                                                              \
{                                                                                                                      \
  return NAME( NS::adl_helper, arch, EVE_FWD(args)...);                                                                \
}                                                                                                                      \
using callable_tag_type     = TYPE                                                                                     \
/**/

// THIS MACRO IS DUPLICATED TO ENSURE ERROR MESSAGE QUALITY
//======================================================================================================================
//! @addtogroup eve_extensions
//! @{
//!   @def   EVE_CALLABLE_OBJECT
//!   @brief Generate the generic function interface for an actual eve::callable
//!
//!   **Defined in Header**
//!
//!   @code
//!   #include <eve/module/core.hpp>
//!   @endcode
//!
//!   Use inside a @callable definition to generate the required EVE protocol of function's resolution based on type
//!   and architecture information using overload from the `eve::_` namespace.
//!
//!   @warning @ref EVE_CALLABLE_OBJECT is mostly used for EVE @callable definition. If you want to use EVE's overload
//!   facility for your own library, use @ref EVE_CALLABLE_OBJECT_FROM.
//!
//!   @param TYPE Current @callable type
//!   @param NAME Function identifier for overloads. Calls to `eve::_::NAME` are supposed to succeed.
//!
//!   @groupheader{Usage}
//!
//!   @ref EVE_CALLABLE_OBJECT generates the expected code for defining a EVE @callable. EVE @callable are function
//!   object which supports decorators and use an external function to specify its implementation.
//!
//!   @ref EVE_CALLABLE_OBJECT relies on its enclosing type to provide at least one declaration of a member function
//!   named `call` which represent the expected prototype of the function object, including potential constraints, and
//!   its associated return type. @ref EVE_CALLABLE_OBJECT also relies on the existence of an appropriate number of
//!   function overloads named `NAME` defined in the eve::_ namespace. Those function contains the implementation
//!   of the @callable overload for each pre-defined function.
//!
//!   @groupheader{Example}
//!
//!   @godbolt{doc/traits/callable_object.cpp}
//! @}
//======================================================================================================================
#define EVE_CALLABLE_OBJECT(TYPE,NAME)                                                                                 \
template<typename... Args>                                                                                             \
EVE_ABI static constexpr auto deferred_call(auto arch, Args&&...args) noexcept                                 \
-> decltype(NAME(eve::_::adl_helper, arch, EVE_FWD(args)...))                                                     \
{                                                                                                                      \
  return NAME(eve::_::adl_helper, arch, EVE_FWD(args)...);                                                        \
}                                                                                                                      \
using callable_tag_type     = TYPE                                                                                     \
/**/

EVE_NAMESPACE::_
{
  template<typename Callable, typename... Args>
   constexpr auto dispatch_call_impl(Callable const& c, Args&&... args)
  {
    using r_t = decltype(c(EVE_FWD(args)...));

    if constexpr (std::is_void_v<r_t>)
    {
      c.behavior(eve::current_api, c.options(), eve::translate(EVE_FWD(args))...);
    }
    else
    {
      auto res = c.behavior(current_api, c.options(), eve::translate(EVE_FWD(args))...);
      if constexpr (has_plain_translation<r_t>)                         return bit_cast_impl(current_api, res, as<r_t>{});
      else if constexpr (std::same_as<decltype(res), r_t>)              return res;
      else if constexpr (requires { translate_into(res, as<r_t>{}); })  return translate_into(res, as<r_t>{});
      else                                                              return res;
    }
  }
}

//======================================================================================================================
//! @addtogroup eve_extensions
//! @{
//!   @def EVE_DISPATCH_CALL
//!   @brief Generate the proper call to current EVE's @callable implementation
//! @}
//======================================================================================================================
#define EVE_DISPATCH_CALL(...) eve::_::dispatch_call_impl(*this, __VA_ARGS__)
/**/

//======================================================================================================================
//! @addtogroup eve_extensions
//! @{
//!   @def EVE_DISPATCH_CALL_NT
//!   @brief Generate the proper call to current EVE's @callable implementation, skips the translation mekanism
//! @}
//======================================================================================================================
#define EVE_DISPATCH_CALL_NT(...) this->behavior(eve::current_api, this->options(), __VA_ARGS__)
/**/

//======================================================================================================================
//! @addtogroup eve_extensions
//! @{
//!   @def EVE_CALLABLE_NAMESPACE
//!   @brief Register a namespace as suitable for containing eve::callable overloads.
//! @}
//======================================================================================================================
#define EVE_CALLABLE_NAMESPACE()                                                                                       \
struct adl_helper_t {};                                                                                                \
inline constexpr auto adl_helper = adl_helper_t {}                                                                     \
/**/

//======================================================================================================================
//! @addtogroup eve_extensions
//! @{
//!   @def EVE_REQUIRES
//!   @brief Flag a function to support delayed calls on given architecture
//! @}
//======================================================================================================================
#define EVE_REQUIRES(ARCH) adl_helper_t const &, ARCH const &
#define EVE_TARGETS(ARCH)   adl_helper_t{}, ARCH{}

// Register eve::_ as the deferred namespace by default
EVE_NAMESPACE::_ { EVE_CALLABLE_NAMESPACE(); }

EVE_NAMESPACE
{
  template<auto Func, typename... Ts>
  using result_t = decltype(Func(std::declval<Ts>()...));
}
