//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <cstddef>

namespace eve::_
{
  // The `undefined` type is used as the fallback value of the lightweight, variable-based type
  // traits. A primary `extern` template variable is declared with this type and the actual trait
  // is materialized through constrained specializations, so that `decltype(trait<T>)` either
  // yields the specialized type or `undefined<...>` when no specialization applies.
  template<typename...> struct undefined;

  // Fallback for variable-based type traits that are parameterized by a width (non-type) value.
  template<std::ptrdiff_t Width, typename... Types> struct undefined_width;
}
