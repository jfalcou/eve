//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"
#include "std_proxy.hpp"

#include <eve/module/core.hpp>
#include <eve/module/math.hpp>

#include <cmath>

//==================================================================================================
//Types tests
//==================================================================================================
TTS_CASE_TPL("Check return types of exp", eve::test::simd::ieee_reals_wf16)
<typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;

  TTS_EXPR_IS(eve::exp(T()), T);
  TTS_EXPR_IS(eve::exp(v_t()), v_t);
};

//==================================================================================================
// exp  tests
//==================================================================================================
TTS_CASE_WITH("Check behavior of exp on wide",
              eve::test::simd::ieee_reals_wf16,
              tts::randoms(eve::minlog, eve::maxlog), tts::randoms(-1.0, 1.0))
  <typename T>(T const& a0, T const& a1)
{
  using v_t = eve::element_type_t<T>;

  TTS_ULP_EQUAL(eve::exp(a0), tts::map([](auto e) -> v_t { return static_cast<v_t>(std_exp(e)); }, a0), 2);
  TTS_ULP_EQUAL(eve::exp(a1), tts::map([](auto e) -> v_t { return static_cast<v_t>(std_exp(e)); }, a1), 2);

  TTS_ULP_EQUAL(eve::exp[eve::pedantic](a0), tts::map([](auto e) -> v_t { return static_cast<v_t>(std_exp(e)); }, a0), 2);
  TTS_ULP_EQUAL(eve::exp[eve::pedantic](a1), tts::map([](auto e) -> v_t { return static_cast<v_t>(std_exp(e)); }, a1), 2);
};

TTS_CASE_TPL("Check behavior of exp on wide (edge cases)", eve::test::simd::ieee_reals_wf16)
<typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;

  TTS_IEEE_EQUAL(eve::exp(T(0.)), T(1));
  TTS_IEEE_EQUAL(eve::exp(T(-0.)), T(1));
  if constexpr( !eve::emulated_abi<eve::wide<eve::element_type_t<T>>> )
    TTS_ULP_EQUAL(eve::exp(eve::minlog(eve::as<T>())), T(0), 0.5);

  if constexpr( eve::platform::supports_invalids )
  {
    TTS_IEEE_EQUAL(eve::exp(eve::nan(eve::as<T>())), eve::nan(eve::as<T>()));
    TTS_IEEE_EQUAL(eve::exp(eve::inf(eve::as<T>())), eve::inf(eve::as<T>()));
    TTS_IEEE_EQUAL(eve::exp(eve::minf(eve::as<T>())), T(0));
    TTS_IEEE_EQUAL(eve::exp[eve::pedantic](eve::nan(eve::as<T>())), eve::nan(eve::as<T>()));
    TTS_IEEE_EQUAL(eve::exp[eve::pedantic](eve::inf(eve::as<T>())), eve::inf(eve::as<T>()));
    TTS_IEEE_EQUAL(eve::exp[eve::pedantic](eve::minf(eve::as<T>())), T(0));
  }

  TTS_ULP_EQUAL(eve::exp[eve::pedantic](T(1)), T(std_exp(v_t(1))), 0.5);
  TTS_ULP_EQUAL(eve::exp[eve::pedantic](T(-1)), T(std_exp(v_t(-1))), 0.5);

  TTS_IEEE_EQUAL(eve::exp[eve::pedantic](T(0.)), T(1));
  TTS_IEEE_EQUAL(eve::exp[eve::pedantic](T(-0.)), T(1));

  if constexpr( eve::platform::supports_denormals )
  {
    TTS_ULP_EQUAL(eve::exp(eve::next(eve::minlog(eve::as<T>()))),
                  T(std_exp(eve::minlog(eve::as<v_t>()))),
                  256.5);
    TTS_ULP_EQUAL(eve::exp[eve::pedantic](eve::minlog(eve::as<T>())),
                  T(std_exp(eve::minlog(eve::as<v_t>()))),
                  0.5);
    TTS_ULP_EQUAL(eve::exp[eve::pedantic](eve::prev(eve::minlog(eve::as<T>()))),
                  T(std_exp(eve::prev(eve::minlog(eve::as<v_t>())))),
                  0.5);
  }

  TTS_ULP_EQUAL(eve::exp[eve::pedantic](eve::minlogdenormal(eve::as<T>())),
                T(std_exp(eve::minlogdenormal(eve::as<v_t>()))),
                0);
  TTS_ULP_EQUAL(eve::exp[eve::pedantic](eve::prev(eve::minlogdenormal(eve::as<T>()))),
                T(std_exp(eve::prev(eve::minlogdenormal(eve::as<v_t>())))),
                0);
};


//==================================================================================================
// Tests for masked exp
//==================================================================================================
TTS_CASE_WITH("Check behavior of eve::masked(eve::exp)(eve::wide)",
              eve::test::simd::ieee_reals_wf16,
              tts::randoms(eve::valmin, eve::valmax),
              tts::logicals(0, 3))
<typename T, typename M>(T const& a0,
                         M const& mask)
{
  TTS_IEEE_EQUAL(eve::exp[mask](a0),
            eve::if_else(mask, eve::exp(a0), a0));
};

TTS_CASE_WITH("Check behavior of exp on wide",
              eve::test::simd::ieee_reals_wf16,
              tts::randoms(-10, 10), tts::randoms(-1.0, 1.0))
<typename T>(T const& a0, T const& a1)
{
   using eve::raw;
   auto prec = tts::prec<T>(0.05, 0.05);
   TTS_RELATIVE_EQUAL(eve::exp(a0), eve::exp[raw](a0), prec);
   TTS_RELATIVE_EQUAL(eve::exp(a1), eve::exp[raw](a1), prec);
   using eve::fast;
   auto prec1 = tts::prec<T>(0.00009, 0.001);
   TTS_RELATIVE_EQUAL(eve::exp(a0), eve::exp[fast](a0), prec1);
   TTS_RELATIVE_EQUAL(eve::exp(a1), eve::exp[fast](a1), prec1);
   if constexpr( spy::supports::fma_ && std::same_as<eve::element_type_t<T>, float> )
     TTS_IEEE_EQUAL(eve::exp[fast](a0), eve::exp(a0));
};
