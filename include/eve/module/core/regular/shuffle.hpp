/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/concept/vectorized.hpp>
#include <eve/utility/overload.hpp>
#include <eve/utility/pattern.hpp>

#include <utility>

#if defined(SPY_COMPILER_IS_GCC) || defined(SPY_COMPILER_IS_CLANG)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wshadow"
#endif

//TODO DOC
EVE_NAMESPACE
{
namespace _
{
  // Return types of shuffling a simd_value T, forward-declared for use in shuffle_t and
  // defined once the pattern optimizer is available.
  template<simd_value T, std::ptrdiff_t... I> struct shuffle_result;
  template<simd_value T, typename F> struct shuffle_pattern_result;
}

template<typename Options>
struct shuffle_t : callable<shuffle_t, Options>
{
  template<simd_value T, std::ptrdiff_t... I>
  EVE_ABI constexpr _::shuffle_result<T, I...>::type operator()(T v, pattern_t<I...>) const noexcept
  {
    return EVE_DISPATCH_CALL(v, pattern<I...>);
  }

  template<simd_value T, typename F>
  EVE_ABI constexpr _::shuffle_pattern_result<T, F>::type operator()(T v, as_pattern<F> p) const noexcept
  {
    return EVE_DISPATCH_CALL(v, p);
  }

  EVE_CALLABLE_OBJECT(shuffle_t, shuffle_);
};

inline constexpr auto shuffle = functor<shuffle_t>;
}

#include <eve/module/core/detail/basic_shuffle.hpp>
#include <eve/module/core/detail/generic/find_optimized_shuffle_pattern.hpp>

EVE_NAMESPACE::_
{
  template<simd_value T, std::ptrdiff_t... I>
  struct shuffle_result
  {
    using type = decltype(find_optimized_shuffle_pattern<T::size(), I...>()(std::declval<T>()));
  };

  template<simd_value T, typename F>
  struct shuffle_pattern_result
  {
    using type = decltype(shuffle(std::declval<T>(), fix_pattern<T::size()>(std::declval<F>())));
  };

  template<simd_value T, std::ptrdiff_t... I, callable_options O>
  EVE_ABI constexpr auto
  shuffle_(EVE_REQUIRES(cpu_), O const&, T v, pattern_t<I...>) noexcept
  {
    static_assert(pattern_t<I...> {}.validate(T::size()),
                  "[eve::shuffle] - Shuffle pattern is invalid. Checks its size or values.");

    constexpr auto shuffler = _::find_optimized_shuffle_pattern<T::size(), I...>();
    return shuffler(v);
  }

  template<simd_value T, typename F, callable_options O>
  EVE_ABI constexpr auto
  shuffle_(EVE_REQUIRES(cpu_), O const&, T v, as_pattern<F> p) noexcept
  {
    return shuffle(v, fix_pattern<T::size()>(p));
  }
}

#if defined(SPY_COMPILER_IS_GCC) || defined(SPY_COMPILER_IS_CLANG)                                 \
    || defined(SPY_COMPILER_IS_EMSCRIPTEN)
#pragma GCC diagnostic pop
#endif
