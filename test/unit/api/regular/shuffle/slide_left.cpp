//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"
#include <eve/module/core.hpp>

//==================================================================================================
// slide_left test
//==================================================================================================
TTS_CASE_TPL("Check behavior of slide_left shuffle", eve::test::simd::all_types)
<typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;
  T x{[](int i, int)      { return i; }};
  T y{[](int i, int size) { return i + size; }};

  eve::logical<T> lx = x < 2;
  eve::logical<T> ly = y < 6;

  eve::_::unroll<T::size()>(
    [&]<std::size_t Shift>(std::integral_constant<std::size_t, Shift>) {
    constexpr auto shift = static_cast<int>(Shift);
    T expected([&](int i, int) { return i + shift; });
    T actual = eve::slide_left(x, y, eve::index<shift>);
    TTS_EQUAL(expected, actual);

    eve::logical<T> lexpected([&](int i, int size) {
      if ( i < size - shift ) return (i + shift) < 2;
      else                    return v_t(i + shift) < 6;
    });
    eve::logical<T> lactual = eve::slide_left(lx, ly, eve::index<shift>);

    TTS_EQUAL(lexpected, lactual);
  });
};
