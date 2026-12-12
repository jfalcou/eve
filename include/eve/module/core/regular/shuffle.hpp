/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/overload.hpp>
#include <eve/config.hpp>
#if defined(SPY_COMPILER_IS_GCC) || defined(SPY_COMPILER_IS_CLANG)                                 \
    || defined(SPY_COMPILER_IS_EMSCRIPTEN)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wshadow"
#endif

//TODO DOC
EVE_NAMESPACE
{
EVE_MAKE_CALLABLE(shuffle_, shuffle);
}

#include <eve/module/core/detail/basic_shuffle.hpp>
#include <eve/module/core/detail/generic/find_optimized_shuffle_pattern.hpp>

EVE_NAMESPACE::_
{
template<simd_value T, std::ptrdiff_t... I>
EVE_ABI constexpr auto
shuffle_(EVE_SUPPORTS(cpu_), T v, pattern_t<I...>) noexcept
{
  static_assert(pattern_t<I...> {}.validate(T::size()),
                "[eve::shuffle] - Shuffle pattern is invalid. Checks its size or values.");

  constexpr auto shuffler = _::find_optimized_shuffle_pattern<T::size(), I...>();
  return shuffler(v);
}

template<simd_value T, typename F>
EVE_ABI constexpr auto
shuffle_(EVE_SUPPORTS(cpu_), T v, as_pattern<F> p) noexcept
{
  return shuffle(v, fix_pattern<T::size()>(p));
}
}

#if defined(SPY_COMPILER_IS_GCC) || defined(SPY_COMPILER_IS_CLANG)                                 \
    || defined(SPY_COMPILER_IS_EMSCRIPTEN)
#pragma GCC diagnostic pop
#endif
