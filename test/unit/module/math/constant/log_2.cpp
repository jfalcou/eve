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
TTS_CASE_TPL("Check return types of log_2", eve::test::simd::ieee_reals)
<typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;
  using eve::as;

  TTS_EXPR_IS(eve::log_2(as<T>()), T);
  TTS_EXPR_IS(eve::log_2(as<v_t>()), v_t);
};
//==================================================================================================
// log_2  tests on scalar
//==================================================================================================
TTS_CASE_TPL("Check behavior of log_2 on scalar", eve::test::scalar::ieee_reals)
<typename T>(tts::type<T>)
{
  using eve::as;
  using eve::lower;
  using eve::upper;
  using elt_t = eve::element_type_t<T>;
  if constexpr( sizeof(long double) > sizeof(elt_t) )
  {
    TTS_EXPECT(eve::log_2[eve::lower](as<elt_t>()) < 0.69314718055994530941723212145817656807550013436026l);
    TTS_EXPECT(eve::log_2[eve::upper](as<elt_t>()) > 0.69314718055994530941723212145817656807550013436026l);
  }
  TTS_IEEE_EQUAL(eve::log_2(as<T>()), T(0.69314718055994530941723212145817656807550013436026l));
};

//==================================================================================================
// log_2  tests on wide
//==================================================================================================
TTS_CASE_TPL("Check behavior of log_2 on scalar", eve::test::simd::ieee_reals)
<typename T>(tts::type<T>)
{
  using eve::as;
  using eve::lower;
  using eve::upper;
  TTS_EXPECT(eve::all(eve::test::is_near(eve::next(eve::log_2[eve::lower](as<T>())), eve::log_2[eve::upper](as<T>()))));
};


//==================================================================================================
// simd Tests for masked log_2
//==================================================================================================
TTS_CASE_WITH("Check behavior of log_2[mask] on :wide)",
              eve::test::simd::ieee_reals,
              tts::randoms(eve::valmin, eve::valmax),
              tts::logicals(0, 3))
<typename T, typename M>(T const& a0, 
                         M const& mask)
{
  TTS_IEEE_EQUAL(eve::log_2[mask](eve::as(a0)), eve::if_else(mask, eve::log_2(eve::as(a0)), eve::zero));
};
