//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"
#include "std_proxy.hpp"
#include <eve/module/math.hpp>
#include <cmath>

//==================================================================================================
// Types tests
//==================================================================================================
TTS_CASE_TPL("Check return types of expm1", eve::test::simd::ieee_reals_wf16)
<typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;

  TTS_EXPR_IS(eve::expm1(T()), T);
  TTS_EXPR_IS(eve::expm1(v_t()), v_t);
};

//==================================================================================================
// expm1  tests
//==================================================================================================
TTS_CASE_WITH ( "Check behavior of expm1 on wide"
              , eve::test::simd::ieee_reals_wf16
              , tts::randoms(eve::minlog, eve::maxlog), tts::randoms(-1.0, 1.0)
              )
  <typename T>(T const& a0, T const& a1)
{
  using v_t = eve::element_type_t<T>;

  TTS_ULP_EQUAL(eve::expm1(a0), tts::map([](auto e) -> v_t { return static_cast<v_t>(std_expm1(e)); }, a0), 30);
  TTS_ULP_EQUAL(eve::expm1(a1), tts::map([](auto e) -> v_t { return static_cast<v_t>(std_expm1(e)); }, a1), 2);
  TTS_ULP_EQUAL(eve::expm1[eve::pedantic](a0), tts::map([](auto e) -> v_t { return static_cast<v_t>(std_expm1(e)); }, a0), 30);
  TTS_ULP_EQUAL(eve::expm1[eve::pedantic](a1), tts::map([](auto e) -> v_t { return static_cast<v_t>(std_expm1(e)); }, a1), 2);
};

TTS_CASE_TPL("Check return types of expm1", eve::test::simd::ieee_reals_wf16)
  <typename T>(tts::type<T>)
{
  if constexpr( eve::platform::supports_invalids )
  {
    TTS_IEEE_EQUAL(eve::expm1(eve::nan(eve::as<T>())), eve::nan(eve::as<T>()));
    TTS_IEEE_EQUAL(eve::expm1(eve::inf(eve::as<T>())), eve::inf(eve::as<T>()));
    TTS_IEEE_EQUAL(eve::expm1(eve::minf(eve::as<T>())), T(-1));
    TTS_IEEE_EQUAL(eve::expm1(eve::valmax(eve::as<T>())), eve::inf(eve::as<T>()));
  }
  TTS_IEEE_EQUAL(eve::expm1(eve::valmin(eve::as<T>())), T(-1));

  TTS_EXPECT(eve::all(eve::is_negative(eve::expm1(T(-0.)))));
  TTS_EXPECT(eve::all(eve::is_positive(eve::expm1(T(0.)))));

  TTS_IEEE_EQUAL(eve::expm1(T(0)), T(0));
  TTS_IEEE_EQUAL(eve::expm1(T(-0.)), T(0));

  using v_t = eve::element_type_t<T>;
  TTS_ULP_EQUAL(eve::expm1(T(1)), T(std_expm1(v_t(1))), 0.5);
  TTS_ULP_EQUAL(eve::expm1(T(-1)), T(std_expm1(v_t(-1))), 0.5);
};

//==================================================================================================
// Tests for masked expm1
//==================================================================================================
TTS_CASE_WITH ( "Check behavior of eve::masked(eve::expm1)(eve::wide)"
              , eve::test::simd::ieee_reals_wf16
              , tts::randoms(eve::valmin, eve::valmax), tts::logicals(0, 3)
              )
<typename T, typename M>(T const& a0, M const& mask)
{
  TTS_IEEE_EQUAL(eve::expm1[mask](a0),eve::if_else(mask, eve::expm1(a0), a0));
};
