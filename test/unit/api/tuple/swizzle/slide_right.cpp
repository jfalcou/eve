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
TTS_CASE_TPL( "Check behavior of slide_right swizzle", eve::test::scalar::all_types)
<typename T>(tts::type<T>)
{
  using s_t = kumi::tuple<std::int8_t,T,double>;
  using w_t = eve::wide<s_t>;

  w_t data = [](auto i, auto) { return  s_t { static_cast<std::int8_t>(65+i)
                                            , static_cast<T>(i + 1)
                                            , 1.5*(1+i)
                                            };
                              };

  eve::_::unroll<w_t::size()>
  ( [&]<typename Shift>(Shift)
  {
    constexpr auto shift = static_cast<std::ptrdiff_t>(Shift::value);
    eve::wide<s_t> ref =  [&](auto i, auto )
                          {
                            return (i < shift) ? s_t{} : data.get(i - shift);
                          };

    TTS_EQUAL( eve::slide_right(data,eve::index<shift>)                         , ref );
    TTS_EQUAL( eve::shuffle(data,slide_right_pattern<shift,w_t::size()>)        , ref );
  }
  );
};
