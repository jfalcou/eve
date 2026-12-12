//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/same_lanes.hpp>
#include <eve/detail/invoke.hpp>

#include <concepts>
#include <type_traits>

EVE_NAMESPACE
{
  // `eve::invocable` derives from `_::invoke`, the std::invoke-style dispatch implemented in
  // `eve/detail/invoke.hpp`. It covers plain callables and member pointers (on objects,
  // reference_wrappers and pointer-like objects), all checked in the immediate context, so a
  // non-invocable argument is a substitution failure rather than a hard error from a deduced
  // return type.
  template<typename F, typename... Args>
  concept invocable = requires(F&& f, Args&&... args)
  {
    _::invoke(EVE_FWD(f), EVE_FWD(args)...);
  };

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @brief std::predicate but doesn't require regularity
  //!
  //! @tparam T
  //================================================================================================
  template <typename T, typename ... Args>
  concept irregular_predicate = requires (T&& f, Args&&... args) {
    { !f(EVE_FWD(args)...) } -> std::convertible_to<bool>;
  };
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @brief Specifies that the function `Op`, when called with arguments of types `Args...`,
  //!        returns a value convertible to `R`.
  //!
  //! @tparam Op The function type
  //! @tparam R The expected return type
  //! @tparam Args The arguments types
  //================================================================================================
  template <typename Op, typename R, typename... Args>
  concept invocable_returning = requires (Op op, Args&& ... args) {
    { op(std::forward<Args>(args)...) } -> std::convertible_to<R>;
  };
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @brief Specifies a predicate that returns a logical value
  //! @brief Specifies a predicate that accepts [simd values](@ref eve::simd_value) of the same
  //!        width and returns a [logical simd value](@ref eve::logical_simd_value) of the same
  //!        width.
  //!
  //! @tparam Op The predicate to check
  //! @tparam Args The arguments passed to the predicate
  //================================================================================================
  template <typename Op, typename... Args>
  concept simd_predicate = (simd_value<Args> && ...) && requires (Op op, Args&& ... args) {
    { op(std::forward<Args>(args)...) } -> logical_simd_value;
    { op(std::forward<Args>(args)...) } -> same_lanes<Args...>;
  };
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @ingroup eve_simd_concepts
  //! @{
  //! @brief Specifies that `Op` is a abelian monoid function operating on values of type `T`.
  //!
  //! @tparam Op
  //! @tparam T
  //================================================================================================
  template <typename Op, typename T>
  concept abelian_monoid = invocable_returning<Op, T, T, T>;
  //================================================================================================
  //! @}
  //================================================================================================
}
