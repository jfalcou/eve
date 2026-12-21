//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/wide_forward.hpp>
#include <cstddef>
#include <type_traits>

EVE_NAMESPACE
{
  template<typename Type>
  inline constexpr std::size_t pointer_alignment_v = 0ULL;

  template<typename Type>
  inline constexpr std::size_t pointer_alignment_v<Type*> = alignof(Type);

  template<typename Type>
  inline constexpr std::size_t pointer_alignment_v<Type const*> = alignof(Type);

  template<typename Type>
  using pointer_alignment_t = std::integral_constant<std::size_t, pointer_alignment_v<Type>>;

  template<typename Type>
  inline constexpr std::size_t alignment_v = alignof(Type);

  template<typename Type, std::ptrdiff_t Width>
  inline constexpr std::size_t alignment_v<wide<Type, Width>> = wide<Type, Width>::alignment();

  template<typename Type>
  inline constexpr std::size_t alignment_v<logical<Type>> = alignment_v<Type>;

  template<typename Type, std::ptrdiff_t Width>
  inline constexpr std::size_t alignment_v<logical<wide<Type, Width>>> = logical<wide<Type, Width>>::alignment();

  template<typename Type>
  using alignment_t = std::integral_constant<std::size_t, alignment_v<Type>>;
}
