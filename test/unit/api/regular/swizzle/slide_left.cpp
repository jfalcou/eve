//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"
#include <eve/module/core.hpp>
#include <eve/logical.hpp>
#include <eve/wide.hpp>
#include <bit>

template<std::ptrdiff_t Shift, std::ptrdiff_t N>
inline constexpr
auto slide_left_pattern = eve::fix_pattern<N> ( [](auto i, auto c)
                                                {
                                                  return (i+Shift) < c ? i+Shift : eve::na_;
                                                }
                                              );

//==================================================================================================
// slide_left test
//==================================================================================================
TTS_CASE_WITH ( "Check behavior of slide_left swizzle"
              , eve::test::simd::all_types
              , tts::randoms(eve::valmin, eve::valmax), tts::logicals(0, 1)
              )
<typename T, typename L>(T simd, L logicals)
{
  eve::_::unroll<T::size()>
  ( [&]<typename Shift>(Shift)
  {
    constexpr auto shift = static_cast<std::ptrdiff_t>(Shift::value);
    T ref = [=](auto i, auto c)
            {
              return (i + shift) < c ? simd.get(i + shift) : 0;
            };

    L lref  = [=](auto i, auto c)
              {
                using l_t = typename L::value_type;
                return l_t{ (i + shift) < c};
              };

    TTS_EQUAL(eve::slide_left(simd,eve::index<shift>)             , ref)
    << "simd: " << simd << "\n"
    << "ref: " << ref << "\n"
    << "SHFT: " << shift << "\n"
    << "out: " << eve::slide_left(simd,eve::index<shift>) << "\n";
    TTS_EQUAL(eve::slide_left(logicals,eve::index<shift>), lref);

    TTS_EQUAL( eve::shuffle(simd,slide_left_pattern<shift,T::size()>)     , ref   );
    TTS_EQUAL( eve::shuffle(logicals,slide_left_pattern<shift,T::size()>) , lref  );
  }
  );
};
