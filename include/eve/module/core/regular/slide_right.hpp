//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

//TODO DOC

#include <eve/arch.hpp>
#include <eve/detail/meta.hpp>
#include <eve/concept/vectorized.hpp>
#include <eve/utility/overload.hpp>
#include <eve/utility/pattern.hpp>

#include <array>

EVE_NAMESPACE
{
template<typename Options>
struct slide_right_t : callable<slide_right_t, Options>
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

  EVE_CALLABLE_OBJECT(slide_right_t, slide_right_);
};

inline constexpr auto slide_right = functor<slide_right_t>;

template<std::ptrdiff_t Shift, std::ptrdiff_t N>
inline constexpr auto slide_right_pattern = fix_pattern<N>([](auto i, auto)
                                                           { return i < Shift ? na_ : i - Shift; });

namespace _
{
  //==============================================================================================
  // Classify a pattern as a slide_right
  template<std::ptrdiff_t... I>
  inline constexpr std::ptrdiff_t is_slide_right = []()
  {
    constexpr std::ptrdiff_t         card = sizeof...(I);
    std::array<std::ptrdiff_t, card> ref  = {I...};

    std::ptrdiff_t found = 0;
    for( std::ptrdiff_t n = 1; n < card; ++n )
    {
      std::array<std::ptrdiff_t, card> cur;
      for( std::ptrdiff_t i = 0; i < card; i++ ) cur[i] = (i < n) ? -1 : i - n;

      if( ref == cur ) return n;
    }

    return found;
  }();
}
}

#include <eve/module/core/regular/impl/slide_right.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/regular/impl/simd/x86/slide_right.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/neon/slide_right.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/sve/slide_right.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/module/core/regular/impl/simd/ppc/slide_right.hpp>
#endif
