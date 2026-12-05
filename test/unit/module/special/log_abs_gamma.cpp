//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/module/core.hpp>
#include <eve/module/special.hpp>

#include <cmath>

//==================================================================================================
// Types tests
//==================================================================================================
TTS_CASE_TPL("Check return types of log_abs_gamma", eve::test::simd::ieee_reals)
<typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;

  TTS_EXPR_IS(eve::log_abs_gamma(T()), T);
  TTS_EXPR_IS(eve::log_abs_gamma(v_t()), v_t);
};

//==================================================================================================
// log_abs_gamma  tests
//==================================================================================================
TTS_CASE_WITH("Check behavior of log_abs_gamma on wide",
              eve::test::simd::ieee_reals,
              tts::randoms(-10000.0, 10000.0))
<typename T>(T const& a0)
{
  using v_t = eve::element_type_t<T>;
  using eve::log_abs_gamma;
  TTS_RELATIVE_EQUAL(log_abs_gamma(a0), tts::map([&](auto e) -> v_t { return std::lgamma(e); }, a0), 0.1);

  TTS_ULP_EQUAL(log_abs_gamma(T(0.5)), T(std::lgamma(v_t(0.5))), 1.);
  TTS_ULP_EQUAL(log_abs_gamma(T(-35)), T(std::lgamma(v_t(-35))), 0.5);
  TTS_ULP_EQUAL(log_abs_gamma(T(-75.3)), T(std::lgamma(v_t(-75.3))), 1);

  if constexpr( eve::platform::supports_invalids )
  {
    TTS_IEEE_EQUAL(log_abs_gamma(eve::nan(eve::as<T>())), eve::nan(eve::as<T>()));
    TTS_IEEE_EQUAL(log_abs_gamma(eve::inf(eve::as<T>())), eve::inf(eve::as<T>()));
    TTS_IEEE_EQUAL(log_abs_gamma(eve::minf(eve::as<T>())), eve::inf(eve::as<T>()));
  }
  TTS_IEEE_EQUAL(log_abs_gamma(T(0)), eve::inf(eve::as<T>()));
  TTS_IEEE_EQUAL(log_abs_gamma(T(-0.)), eve::inf(eve::as<T>()));
  TTS_IEEE_EQUAL(log_abs_gamma(T(1)), T(0));
  TTS_IEEE_EQUAL(log_abs_gamma(T(2)), T(0));
  TTS_IEEE_EQUAL(log_abs_gamma(T(3)), T(std::log(2.0)));
  TTS_IEEE_EQUAL(log_abs_gamma(T(5)), T(std::log(24.0)));
};

TTS_CASE_TPL("Check log_abs_gamma on a wide mixing huge negative and finite values", eve::test::simd::ieee_reals)
<typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;
  using l_t = eve::as_logical_t<T>;

  T   y     = [](auto i, auto) { return v_t(i) + v_t(0.5); };
  l_t first = [](auto i, auto) { return i == 0; };
  T   ref   = eve::if_else(first, eve::inf(eve::as<T>()), eve::log_abs_gamma(y));

  TTS_IEEE_EQUAL(eve::log_abs_gamma(eve::if_else(first, T(-1e30), y)), ref);
  if constexpr( eve::platform::supports_infinites )
    TTS_IEEE_EQUAL(eve::log_abs_gamma(eve::if_else(first, eve::minf(eve::as<T>()), y)), ref);
};


//==================================================================================================
// Tests for masked log_abs_gamma
//==================================================================================================
TTS_CASE_WITH("Check behavior of eve::masked(eve::log_abs_gamma)(eve::wide)",
              eve::test::simd::ieee_reals,
              tts::randoms(-10000.0, 10000.0),
              tts::logicals(0, 3))
<typename T, typename M>(T const& a0,
                         M const& mask)
{
  TTS_IEEE_EQUAL(eve::log_abs_gamma[mask](a0),
                 eve::if_else(mask, eve::log_abs_gamma(a0), a0));
};


//==================================================================================================
// raw and fast reach log, which computes in float when the element is double: the domain is float's.
//==================================================================================================
constexpr auto float_domain_max = []<typename T>(eve::as<T> const& tgt)
{
  using v_t = eve::element_type_t<T>;
  if constexpr(std::same_as<v_t, double>) return T(eve::valmax(eve::as<float>()));
  else                                    return eve::valmax(tgt);
};

TTS_CASE_WITH("Check behavior of log_abs_gamma on wide",
              eve::test::simd::ieee_reals,
              tts::randoms(10.0, tts::constant(float_domain_max))
                           , tts::randoms(5.0, 20.0)
                           // stays clear of the pole at -10: a2 is negated below
                           , tts::randoms(9.2, 9.8)
                           
             )
  <typename T>(T const& a0, T const& a1, T  a2)
{
  using eve::raw;
  using eve::fast;;
  a2 = -a2;
  auto prec = tts::prec<T>(0.2, 0.2);
  TTS_RELATIVE_EQUAL(eve::log_abs_gamma(a0), eve::log_abs_gamma[raw](a0), prec);
  TTS_RELATIVE_EQUAL(eve::log_abs_gamma(a1), eve::log_abs_gamma[raw](a1), prec);
  TTS_RELATIVE_EQUAL(eve::log_abs_gamma(a2), eve::log_abs_gamma[raw](a2), prec);
  auto prec1 = tts::prec<T>(0.04, 0.03);
  TTS_RELATIVE_EQUAL(eve::log_abs_gamma(a0), eve::log_abs_gamma[fast](a0), prec1);
  TTS_RELATIVE_EQUAL(eve::log_abs_gamma(a1), eve::log_abs_gamma[fast](a1), prec1);
  TTS_RELATIVE_EQUAL(eve::log_abs_gamma(a2), eve::log_abs_gamma[fast](a2), prec1);

};
