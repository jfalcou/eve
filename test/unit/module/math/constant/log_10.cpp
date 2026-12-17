//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/module/core.hpp>
#include <eve/module/math.hpp>

#include <cmath>
#include <iomanip>

//==================================================================================================
// Types tests
//==================================================================================================
TTS_CASE_TPL("Check return types of log_10", eve::test::simd::ieee_reals)
<typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;
  using eve::as;

  TTS_EXPR_IS(eve::log_10(as<T>()), T);
  TTS_EXPR_IS(eve::log_10(as<v_t>()), v_t);
};
//==================================================================================================
// log_10  tests on scalar
//==================================================================================================
TTS_CASE_TPL("Check behavior of log_10 on scalar", eve::test::scalar::ieee_reals)
<typename T>(tts::type<T>)
{
  using eve::as;
  using eve::lower;
  using eve::upper;
  using elt_t = eve::element_type_t<T>;
  if constexpr( sizeof(long double) > sizeof(elt_t) )
  {
    TTS_EXPECT(eve::log_10[eve::lower](as<elt_t>()) < 2.30258509299404568401799145468436420760110148862877l);
    TTS_EXPECT(eve::log_10[eve::upper](as<elt_t>()) > 2.30258509299404568401799145468436420760110148862877l);
  }
  TTS_IEEE_EQUAL(eve::log_10(as<T>()), T(2.30258509299404568401799145468436420760110148862877l));
};

//==================================================================================================
// log_10  tests on wide
//==================================================================================================
TTS_CASE_TPL("Check behavior of log_10 on scalar", eve::test::simd::ieee_reals)
<typename T>(tts::type<T>)
{
  using eve::as;
  using eve::lower;
  using eve::upper;
  TTS_EXPECT(eve::all(eve::test::is_near(eve::next(eve::log_10[eve::lower](as<T>())), eve::log_10[eve::upper](as<T>()))));
};


//==================================================================================================
// simd Tests for masked log_10
//==================================================================================================
TTS_CASE_WITH("Check behavior of log_10[mask] on :wide)",
              eve::test::simd::ieee_reals,
              tts::randoms(eve::valmin, eve::valmax),
              tts::logicals(0, 3))
<typename T, typename M>(T const& a0, 
                         M const& mask)
{
  TTS_IEEE_EQUAL(eve::log_10[mask](eve::as(a0)), eve::if_else(mask, eve::log_10(eve::as(a0)), eve::zero));
};
