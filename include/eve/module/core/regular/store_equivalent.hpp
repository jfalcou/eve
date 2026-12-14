//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/concept/memory.hpp>
#include <eve/utility/overload.hpp>

EVE_NAMESPACE
{
  namespace _
  {
    // Result type of store_equivalent for a (condition, value, pointer) triplet: the
    // store_equivalent_ overload's return type resolved for the triplet, i.e. the
    // customization if one is available for the triplet, else the unchanged
    // (condition, value, pointer) tuple. Defined after store_equivalent_t so that it
    // can resolve through the callable's `deferred_call`.
    template<typename Options, typename C, typename T, typename Ptr>
    struct store_equivalent_result;
  }
// DOC TODO
//================================================================================================
//! @addtogroup eve_memory
//! @{
//!   @var store_equivalent
//!
//!   @brief Callable object, customisation point.
//!   If an iterator's store operation can be done as a store to some other
//!   iterator/pointer - this is a transformation to customize.
//!
//!   Should return new ignore/value/pointer triplet
//!
//!   By default returns ignore/value/pointer tuple, unchanged.
//!
//!   Customization is done by providing a `store_equivalent_` overload for the pointer
//!   type (see the new-model callable protocol).
//!
//! @}
//================================================================================================
template<typename Options>
struct store_equivalent_t : callable<store_equivalent_t, Options>
{
  template<relative_conditional_expr C, typename T, simd_compatible_ptr<T> Ptr>
  EVE_ABI constexpr _::store_equivalent_result<Options, C, T, Ptr>::type
  operator()(C c, T v, Ptr ptr) const
  {
    return EVE_DISPATCH_CALL(c, v, ptr);
  }

  EVE_CALLABLE_OBJECT(store_equivalent_t, store_equivalent_);
};

inline constexpr auto store_equivalent = functor<store_equivalent_t>;

//================================================================================================
//! @addtogroup eve_memory
//! @{
//!   @concept has_store_equivalent
//!
//!   @brief tests if `store_equivalent` has a non-default definition for
//!          a value and a pointer.
//! @}
//================================================================================================
template<typename T, typename Ptr>
concept has_store_equivalent = simd_compatible_ptr<Ptr, T> &&(
    !std::same_as<kumi::tuple<ignore_none_, T, Ptr>,
                  decltype(store_equivalent(ignore_none, std::declval<T>(), std::declval<Ptr>()))>);
}

EVE_NAMESPACE::_
{
template<typename Options, typename C, typename T, typename Ptr>
struct store_equivalent_result
{
  using type = decltype(store_equivalent_t<Options>::deferred_call(
      eve::current_api, Options{}, std::declval<C>(), std::declval<T>(), std::declval<Ptr>()));
};

template<relative_conditional_expr C, typename T, simd_compatible_ptr<T> Ptr, callable_options O>
 auto
store_equivalent_(EVE_REQUIRES(cpu_), O const&, C c, T v, Ptr ptr)
{
  return kumi::tuple<C, T, Ptr> {c, v, ptr};
}
}
