//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/vectorized.hpp>
#include <eve/detail/abi.hpp>
#include <eve/detail/meta.hpp>
#include <eve/module/core/regular/slide_right.hpp>
#include <eve/utility/pattern.hpp>

EVE_NAMESPACE::_
{
template<simd_value Wide, std::ptrdiff_t Shift, callable_options O>
 auto
slide_left_(EVE_REQUIRES(cpu_), O const&, Wide v, index_t<Shift>) noexcept requires(Shift <= Wide::size())
{
  using type = typename Wide::value_type;
  if constexpr( Shift == 0 ) return v;
  else if constexpr( Shift == Wide::size() ) return Wide{type{0}};
  else if constexpr( aggregated_abi<Wide> )
  {
    if constexpr( Shift >= Wide::size() / 2 )
    {
      // We slide so much the upper part is full of zero
      // and the lower part is a slide of the former higher part
      auto h = v.slice(upper_);
      return Wide {slide_left(h, index<Shift - Wide::size() / 2>), decltype(h) {type{0}}};
    }
    else
    {
      auto [l, h] = v.slice();
      l           = slide_left(l, h, index<Shift>);
      h           = slide_left(h, index<Shift>);

      return Wide {l, h};
    }
  }
  else if constexpr( bundle_abi<typename Wide::abi_type> )
  {
    return Wide(kumi::map([]<typename T>(T m) { return slide_left(m, index<Shift>); }, v));
  }
  else
  {
    if constexpr( logical_value<Wide> && Wide::abi_type::is_wide_logical )
    {
      return bit_cast(slide_left(v.bits(), index<Shift>), as<Wide> {});
    }
    else { return basic_shuffle(v, slide_left_pattern<Shift, Wide::size()>); }
  }
}

template<simd_value Wide, std::ptrdiff_t Shift, callable_options O>
 Wide
slide_left_(EVE_REQUIRES(cpu_), O const&, Wide x, Wide y, index_t<Shift>) noexcept
    requires(Shift <= Wide::size())
{
  // [ abcd ], [ 0123 ] slide left  1 => [ bcd0 ]
  //                    slide right 3 => [ bcd0 ]
  return slide_right(x, y, index<Wide::size() - Shift>);
}
}
