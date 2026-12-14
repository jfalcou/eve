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

template<std::ptrdiff_t Shift, eve::width_type N>
inline constexpr
auto slide_right_pattern  = eve::fix_pattern<N>([](auto i, auto )
                                                {
                                                  return i<Shift ? eve::na_ : i-Shift;
                                                });

//==================================================================================================
// slide_right test
//==================================================================================================
TTS_CASE_WITH( "Check behavior of slide_right swizzle"
        , eve::test::simd::all_types
        ,  tts::randoms(eve::valmin, eve::valmax)
                              , tts::logicals(0, 1)
                              
        )
<typename T, typename L>(T simd, L logicals)
{
  eve::_::unroll<T::size()>
  ( [&]<typename Shift>(Shift)
  {
    constexpr auto shift = static_cast<std::ptrdiff_t>(Shift::value);
    T ref = [=](auto i, auto)
            {
              return (i < shift) ? 0 : simd.get(i - shift);
            };

    L lref  = [=](auto i, auto)
              {
                using l_t = typename L::value_type;
                return l_t{ i >= shift};
              };

    TTS_EQUAL(eve::slide_right(simd    ,eve::index<shift>), ref);
    TTS_EQUAL(eve::slide_right(logicals,eve::index<shift>), lref);

    TTS_EQUAL( eve::shuffle(simd, slide_right_pattern<shift,T::size()>)    , ref   );
    TTS_EQUAL( eve::shuffle(logicals,slide_right_pattern<shift,T::size()>) , lref  );
  }
  );
};

#ifndef EVE_NO_SIMD

TTS_CASE( "Check behavior of smaller 8bytes with garbage" )
{
  using full_t = eve::wide<std::uint8_t, 8>;
  using small_t = eve::wide<std::uint8_t, 2>;

  full_t  full ([](int i, int) { return i > 2 ? 255 : 5 - i; });
  small_t cast_down = eve::bit_cast(full, eve::as<small_t>{});

  small_t expected{0, 5};
  small_t actual   = eve::slide_right(cast_down, eve::index<1>);
  TTS_EQUAL(expected, actual);
};

#endif  // EVE_NO_SIMD
