//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/vectorized.hpp>
#include <eve/utility/overload.hpp>
#include <eve/utility/pattern.hpp>

// TODO DOC
EVE_NAMESPACE
{
// The type is named slide_left_v1_t (rather than slide_left_t) because the latter is already
// used by the named-shuffle slide_left2 in named_shuffles/slide.hpp.
template<typename Options>
struct slide_left_v1_t : callable<slide_left_v1_t, Options>
{
  template<simd_value Wide, std::ptrdiff_t Shift>
  EVE_ABI constexpr Wide operator()(Wide v, index_t<Shift>) const noexcept
  requires(Shift <= Wide::size())
  {
    return EVE_DISPATCH_CALL(v, index<Shift>);
  }

  template<simd_value Wide, std::ptrdiff_t Shift>
  EVE_ABI constexpr Wide operator()(Wide x, Wide y, index_t<Shift>) const noexcept
  requires(Shift <= Wide::size())
  {
    return EVE_DISPATCH_CALL(x, y, index<Shift>);
  }

  EVE_CALLABLE_OBJECT(slide_left_v1_t, slide_left_);
};

inline constexpr auto slide_left = functor<slide_left_v1_t>;

template<std::ptrdiff_t Shift, std::ptrdiff_t N>
inline constexpr auto slide_left_pattern =
    fix_pattern<N>([](auto i, auto c) { return (i + Shift) < c ? i + Shift : na_; });

namespace _
{
  //==============================================================================================
  // Classify a pattern as a slide_left
  template<std::ptrdiff_t... I>
  inline constexpr std::ptrdiff_t is_slide_left = []()
  {
    constexpr std::ptrdiff_t         card = sizeof...(I);
    std::array<std::ptrdiff_t, card> ref  = {I...};

    std::ptrdiff_t found = 0;
    for( std::ptrdiff_t n = 1; n < card; ++n )
    {
      std::array<std::ptrdiff_t, card> cur;
      for( std::ptrdiff_t i = 0; i < card; i++ ) cur[i] = (i + n < card) ? i + n : -1;

      if( ref == cur ) found = n;
    }

    return found;
  }();
}
}

#include <eve/arch.hpp>
#include <eve/module/core/regular/impl/slide_left.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/regular/impl/simd/x86/slide_left.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/neon/slide_left.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/sve/slide_left.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/module/core/regular/impl/simd/ppc/slide_left.hpp>
#endif
