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

#if __has_include(<boost/math/special_functions/lambert_w.hpp>)
#include <boost/math/special_functions/lambert_w.hpp>
#define EVE_HAS_BOOST
#endif

#if defined(EVE_HAS_BOOST)
//==================================================================================================
// Types tests
//==================================================================================================
TTS_CASE_TPL("Check return types of lambert", eve::test::simd::ieee_reals)
<typename T>(tts::type<T>)
{
  using v_t  = eve::element_type_t<T>;
  using t_t = decltype(eve::zip(std::declval<T>(),std::declval<T>()));

  TTS_EXPR_IS(eve::lambert(T()), t_t);
  TTS_EXPR_IS(eve::lambert(v_t()), (kumi::tuple<v_t, v_t>));
};

//==================================================================================================
// lambert  tests
//==================================================================================================
// Near -1.6e-38, W-1 is about -90 and exp(W-1) is denormal, where armv7 answers NaN. eve promises
// nothing on denormals, so the negative draws stop at -eps.
constexpr auto minus_eps = tts::constant([](auto tgt) { return -eve::eps(tgt); });

TTS_CASE_WITH("Check behavior of lambert on wide",
              eve::test::simd::ieee_reals,
              tts::randoms(-0.367879, 0.367879),
                            tts::randoms(-0.367879, minus_eps),
                            tts::randoms(0, 10.0),
                            tts::randoms(-0.367879, -0.367879 + 1.0e-6))
<typename T>(T a0, T a1, T a2, T a3)
{
  using elt_t = eve::element_type_t<T>;
  if constexpr( eve::platform::supports_invalids )
  {
    {
      auto [w0, wm1] = eve::lambert(eve::nan(eve::as<T>()));
      TTS_IEEE_EQUAL(w0, eve::nan(eve::as<T>()));
      TTS_IEEE_EQUAL(wm1, eve::nan(eve::as<T>()));
    }
    {
      auto [w0, wm1] = eve::lambert(eve::inf(eve::as<T>()));
      TTS_IEEE_EQUAL(w0, eve::inf(eve::as<T>()));
      TTS_IEEE_EQUAL(wm1, eve::inf(eve::as<T>()));
    }
    {
      auto [w0, wm1] = eve::lambert(eve::mone(eve::as<T>()));
      TTS_IEEE_EQUAL(w0, eve::nan(eve::as<T>()));
      TTS_IEEE_EQUAL(wm1, eve::nan(eve::as<T>()));
    }
  }
  {
    auto [w0, wm1] = eve::lambert(eve::zero(eve::as<T>()));
    TTS_IEEE_EQUAL(w0, eve::zero(eve::as<T>()));
    TTS_IEEE_EQUAL(wm1, eve::zero(eve::as<T>()));
  }
  {
    auto [w0, wm1] = eve::lambert(eve::mzero(eve::as<T>()));
    TTS_IEEE_EQUAL(w0, eve::zero(eve::as<T>()));
    TTS_IEEE_EQUAL(wm1, eve::minf(eve::as<T>()));
  }
  {
    using v_t    = eve::element_type_t<T>;
    auto std_w0  = [](auto v) -> v_t { return boost::math::lambert_w0(v); };
    auto std_wm1 = [](auto v) -> v_t
    { return eve::is_positive(v) ? boost::math::lambert_w0(v) : boost::math::lambert_wm1(v); };
    {
      // W0(x) is x at first order, so eve answers zero where the reference gives a denormal.
      elt_t tol      = 10000 * eve::eps(eve::as<elt_t>());
      auto [w0, wm1] = eve::lambert(a0);
      TTS_ABSOLUTE_EQUAL(w0, tts::map(std_w0, a0), tol);
      // The branches meet at -1/e, where W behaves like a square root: the claim is loose there.
      TTS_RELATIVE_EQUAL(wm1, tts::map(std_wm1, a0), 0.1);
    }
    {
      elt_t tol      = 10000 * eve::eps(eve::as<elt_t>());
      auto [w0, wm1] = eve::lambert(a1);
      TTS_ABSOLUTE_EQUAL(w0, tts::map(std_w0, a1), tol);
      // The branches meet at -1/e, where W behaves like a square root: the claim is loose there.
      TTS_RELATIVE_EQUAL(wm1, tts::map(std_wm1, a1), 0.1);
    }
    {
      elt_t tol      = 10000 * eve::eps(eve::as<elt_t>());
      auto [w0, wm1] = eve::lambert(a2);
      TTS_ABSOLUTE_EQUAL(w0, tts::map(std_w0, a2), tol);
      TTS_ABSOLUTE_EQUAL(wm1, tts::map(std_wm1, a2), tol);
    }
    {
      elt_t tol      = 10000 * eve::eps(eve::as<elt_t>());
      auto [w0, wm1] = eve::lambert(a3);
      TTS_ABSOLUTE_EQUAL(w0, tts::map(std_w0, a3), tol);
      TTS_RELATIVE_EQUAL(wm1, tts::map(std_wm1, a3), 0.001);
    }
  }
};

TTS_CASE_WITH("Check behavior of lambert on wide",
              eve::test::simd::ieee_reals,
              tts::randoms(-0.367879, 0.367879),
                            tts::randoms(-0.367879, minus_eps),
                            tts::randoms(0, 10.0),
                            tts::randoms(-0.367879, -0.367879 + 1.0e-6))
<typename T>(T a0, T a1, T a2, T a3)
{
  using elt_t = eve::element_type_t<T>;
  if constexpr( eve::platform::supports_invalids )
  {
    {
      auto [w0, wm1] = eve::lambert(eve::nan(eve::as<T>()));
      TTS_IEEE_EQUAL(w0, eve::nan(eve::as<T>()));
      TTS_IEEE_EQUAL(wm1, eve::nan(eve::as<T>()));
    }
    {
      auto [w0, wm1] = eve::lambert(eve::inf(eve::as<T>()));
      TTS_IEEE_EQUAL(w0, eve::inf(eve::as<T>()));
      TTS_IEEE_EQUAL(wm1, eve::inf(eve::as<T>()));
    }
    {
      auto [w0, wm1] = eve::lambert(eve::mone(eve::as<T>()));
      TTS_IEEE_EQUAL(w0, eve::nan(eve::as<T>()));
      TTS_IEEE_EQUAL(wm1, eve::nan(eve::as<T>()));
    }
  }
  {
    auto [w0, wm1] = eve::lambert(eve::zero(eve::as<T>()));
    TTS_IEEE_EQUAL(w0, eve::zero(eve::as<T>()));
    TTS_IEEE_EQUAL(wm1, eve::zero(eve::as<T>()));
  }
  {
    auto [w0, wm1] = eve::lambert(eve::mzero(eve::as<T>()));
    TTS_IEEE_EQUAL(w0, eve::zero(eve::as<T>()));
    TTS_IEEE_EQUAL(wm1, eve::minf(eve::as<T>()));
  }
  {
    using v_t    = eve::element_type_t<T>;
    auto std_w0  = [](auto v) -> v_t { return boost::math::lambert_w0(v); };
    auto std_wm1 = [](auto v) -> v_t
    { return eve::is_positive(v) ? boost::math::lambert_w0(v) : boost::math::lambert_wm1(v); };
    {
      // W0(x) is x at first order, so eve answers zero where the reference gives a denormal.
      elt_t tol      = 10000 * eve::eps(eve::as<elt_t>());
      auto [w0, wm1] = eve::lambert(a0);
      TTS_ABSOLUTE_EQUAL(w0, tts::map(std_w0, a0), tol);
      // The branches meet at -1/e, where W behaves like a square root: the claim is loose there.
      TTS_RELATIVE_EQUAL(wm1, tts::map(std_wm1, a0), 0.1);
    }
    {
      elt_t tol      = 10000 * eve::eps(eve::as<elt_t>());
      auto [w0, wm1] = eve::lambert(a1);
      TTS_ABSOLUTE_EQUAL(w0, tts::map(std_w0, a1), tol);
      // The branches meet at -1/e, where W behaves like a square root: the claim is loose there.
      TTS_RELATIVE_EQUAL(wm1, tts::map(std_wm1, a1), 0.1);
    }
    {
      elt_t tol      = 10000 * eve::eps(eve::as<elt_t>());
      auto [w0, wm1] = eve::lambert(a2);
      TTS_ABSOLUTE_EQUAL(w0, tts::map(std_w0, a2), tol);
      TTS_ABSOLUTE_EQUAL(wm1, tts::map(std_wm1, a2), tol);
    }
    {
      elt_t tol      = 10000 * eve::eps(eve::as<elt_t>());
      auto [w0, wm1] = eve::lambert(a3);
      TTS_ABSOLUTE_EQUAL(w0, tts::map(std_w0, a3), tol);
      TTS_RELATIVE_EQUAL(wm1, tts::map(std_wm1, a3), 0.001);
    }
  }
};

TTS_CASE_WITH("Check behavior of lambert next to 1 and to the limit of the series at -1/e",
              eve::test::simd::ieee_reals,
              tts::randoms(1.0, 1.001),
              tts::randoms(-0.36692, -0.36688))
<typename T>(T a0, T a1)
{
  using elt_t = eve::element_type_t<T>;
  auto std_w0 = [](auto v) -> elt_t { return boost::math::lambert_w0(v); };
  elt_t tol   = 10000 * eve::eps(eve::as<elt_t>());

  TTS_ABSOLUTE_EQUAL(get<0>(eve::lambert(T(1))), T(0.56714329040978387), tol);
  TTS_ABSOLUTE_EQUAL(get<0>(eve::lambert(a0)), tts::map(std_w0, a0), tol);
  TTS_ABSOLUTE_EQUAL(get<0>(eve::lambert(a1)), tts::map(std_w0, a1), tol);
};
#else
TTS_CASE("Check return types of lambert")
{
  TTS_PASS("SKipping due to no reference available");
};
#endif
