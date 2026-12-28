//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/module/core.hpp>
#include <cmath>

//==================================================================================================
// Types tests
//==================================================================================================
TTS_CASE_TPL("Check return types of mul", eve::test::simd::all_types_wf16)
  <typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;

  // regular
  TTS_EXPR_IS(eve::mul(T(), T()), T);
  TTS_EXPR_IS(eve::mul(T(), v_t()), T);
  TTS_EXPR_IS(eve::mul(v_t(), T()), T);
  TTS_EXPR_IS(eve::mul(v_t(), v_t()), v_t);

  // saturated
  TTS_EXPR_IS(eve::mul[eve::saturated](T(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated](T(), v_t()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated](v_t(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated](v_t(), v_t()), v_t);

  // conditionnal
  TTS_EXPR_IS(eve::mul[eve::logical<T>()](T(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::logical<T>()](T(), v_t()), T);
  TTS_EXPR_IS(eve::mul[eve::logical<v_t>()](T(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::logical<v_t>()](T(), v_t()), T);
  TTS_EXPR_IS(eve::mul[eve::logical<v_t>()](v_t(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::logical<v_t>()](v_t(), v_t()), v_t);
  TTS_EXPR_IS(eve::mul[eve::saturated][eve::logical<T>()](T(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated][eve::logical<T>()](T(), v_t()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated][eve::logical<v_t>()](T(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated][eve::logical<v_t>()](T(), v_t()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated][eve::logical<v_t>()](v_t(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated][eve::logical<v_t>()](v_t(), v_t()), v_t);

  // multi
  TTS_EXPR_IS(eve::mul(T(), T(), T()), T);
  TTS_EXPR_IS(eve::mul(T(), v_t(), T()), T);
  TTS_EXPR_IS(eve::mul(v_t(), T(), T()), T);
  TTS_EXPR_IS(eve::mul(T(), T(), v_t()), T);
  TTS_EXPR_IS(eve::mul(v_t(), v_t(), T()), T);
  TTS_EXPR_IS(eve::mul(v_t(), T(), v_t()), T);
  TTS_EXPR_IS(eve::mul(v_t(), v_t(), v_t()), v_t);

  TTS_EXPR_IS(eve::mul[eve::saturated](T(), T(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated](T(), v_t(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated](v_t(), T(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated](T(), T(), v_t()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated](v_t(), v_t(), T()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated](v_t(), T(), v_t()), T);
  TTS_EXPR_IS(eve::mul[eve::saturated](v_t(), v_t(), v_t()), v_t);
  TTS_EXPR_IS(eve::mul[eve::widen](T(), T()), eve::upgrade_t<T>);
  TTS_EXPR_IS(eve::mul[eve::widen](T(), v_t()), eve::upgrade_t<T>);
  TTS_EXPR_IS(eve::mul[eve::widen](v_t(), T()), eve::upgrade_t<T>);
  TTS_EXPR_IS(eve::mul[eve::widen](v_t(), v_t()), eve::upgrade_t<v_t>);
};

//==================================================================================================
// Three factors agree only while every partial product is representable: past valmax, widen and
// kahan answer infinity against NaN, and mul(mul(a, b), c) infinity where mul(a, b, c) is finite.
//==================================================================================================
constexpr auto cubic_root_of_valmax = []<typename T>(eve::as<T> const&)
{
  using v_t = eve::element_type_t<T>;
  return T(static_cast<v_t>(std::cbrt(static_cast<double>(eve::valmax(eve::as<v_t>())))));
};

constexpr auto minus_cubic_root_of_valmax =
    []<typename T>(eve::as<T> const& tgt) { return -cubic_root_of_valmax(tgt); };

// Only floats turn a partial product into infinity, so integers keep their whole range.
constexpr auto factor_maxi = []<typename T>(eve::as<T> const& tgt)
{
  if constexpr(eve::floating_value<T>) return cubic_root_of_valmax(tgt);
  else                                 return eve::valmax(tgt);
};

constexpr auto factor_mini = []<typename T>(eve::as<T> const& tgt)
{
  if constexpr(eve::floating_value<T>) return minus_cubic_root_of_valmax(tgt);
  else                                 return eve::valmin(tgt);
};

//==================================================================================================
//==  mul simd tests
//==================================================================================================
TTS_CASE_WITH("Check behavior of mul on wide",
              eve::test::simd::all_types_wf16,
              tts::randoms(tts::constant(factor_mini), tts::constant(factor_maxi)),
                            tts::randoms(tts::constant(factor_mini), tts::constant(factor_maxi)),
                            tts::randoms(tts::constant(factor_mini), tts::constant(factor_maxi)))
  <typename T>(T const& a0, T const& a1, T const& a2)
{
  using eve::mul;
  using eve::saturated;
  using eve::lower;
  using eve::upper;
  using eve::strict;

  // On float16 without F16C, mul(a, b, c) is computed in float and rounded once, mul(mul(a, b), c)
  // twice: one ULP apart.
  constexpr double tol = sizeof(eve::element_type_t<T>) == 2 ? 1.0 : 0.5;
  TTS_ULP_EQUAL(mul(a0, a2), tts::map([](auto e, auto f) { return mul(e, f); }, a0, a2), 0.5);
  TTS_ULP_EQUAL(mul[saturated](a0, a2), tts::map([&](auto e, auto f) { return mul[saturated](e, f); }, a0, a2), 0.5);
  TTS_ULP_EQUAL(mul(a0, a1, a2), tts::map([&](auto e, auto f, auto g) { return mul(mul(e, f), g); }, a0, a1, a2), tol);
  TTS_ULP_EQUAL(mul[saturated](a0, a1, a2), tts::map([&](auto e, auto f, auto g) { return mul[saturated](mul[saturated](e, f), g); }, a0, a1, a2), tol);
  TTS_ULP_EQUAL(mul(kumi::tuple{a0, a2}), tts::map([](auto e, auto f) { return mul(e, f); }, a0, a2), 0.5);
  TTS_ULP_EQUAL(mul[saturated](kumi::tuple{a0, a2}), tts::map([&](auto e, auto f) { return mul[saturated](e, f); }, a0, a2), 0.5);
  TTS_ULP_EQUAL(mul(kumi::tuple{a0, a1, a2}), tts::map([&](auto e, auto f, auto g) { return mul(mul(e, f), g); }, a0, a1, a2), tol);
  TTS_ULP_EQUAL(mul[saturated](kumi::tuple{a0, a1, a2}), tts::map([&](auto e, auto f, auto g) { return mul[saturated](mul[saturated](e, f), g); }, a0, a1, a2), tol);
  if constexpr (eve::floating_value<T>)
  {
    TTS_EXPECT(eve::all(mul[upper](a0, a1)  >=  mul[lower](a0, a1)));
    auto ref = mul(a0, a1);
    TTS_EXPECT(eve::all((mul[upper](a0, a1) >= ref) || eve::is_not_finite(ref)));
    TTS_EXPECT(eve::all((mul[lower](a0, a1) <= ref) || eve::is_not_finite(ref)));
    TTS_EXPECT(eve::all((mul[strict][upper](a0, a1) >= ref) || eve::is_not_finite(ref)));
    TTS_EXPECT(eve::all((mul[strict][lower](a0, a1) <= ref) || eve::is_not_finite(ref)));
  }
  using v_t =  eve::element_type_t<T>;
  if constexpr(eve::floating_value<v_t> && sizeof(v_t) >  2)  //looking for pow
  {
    auto t = [](auto p){ return (p == T::size()-1) ? v_t(100) : v_t(5); };
    constexpr auto s = 3*T::size()/2;
    auto tup = kumi::generate<s>(t);
    TTS_RELATIVE_EQUAL(mul(tup), v_t(v_t(100)*std::pow(v_t(5), tup.size() - 1)), tts::prec<T>());
  }
};

TTS_CASE_WITH("Check behavior of mul widen on wide",
              eve::test::simd::all_types_wf16,
              tts::randoms(eve::valmin, eve::valmax),
                            tts::randoms(eve::valmin, eve::valmax),
                            tts::randoms(eve::valmin, eve::valmax))
  <typename T>(T const& a0, T const& a1,  T const&a2)
{
  using eve::mul;
  using eve::widen;
  using eve::convert;
  using eve::as;

  TTS_ULP_EQUAL(mul[widen](a0, a1), mul(eve::upgrade(a0), eve::upgrade(a1)), 0.5);
  TTS_ULP_EQUAL(mul[widen ](a0, a1, a2), mul(eve::upgrade(a0), eve::upgrade(a1), eve::upgrade(a2)), 0.5);
  TTS_ULP_EQUAL(mul[widen ](kumi::tuple{a0, a1}), mul[widen ](a0, a1), 0.5);
  TTS_ULP_EQUAL(mul[widen ](kumi::tuple{a0, a1, a2}), mul[widen ](a0, a1, a2), 0.5);

};

//==================================================================================================
//==  mul modular tests
//==================================================================================================
TTS_CASE_WITH("Check behavior of mul mod on wide",
              eve::test::simd::ieee_reals,
              tts::randoms(0, 96),
                            tts::randoms(0, 96)
             )
  <typename T>(T const& ra0, T const& ra1)
{
  using eve::mul;
  using eve::mod;
  auto a0 = eve::floor(ra0);
  auto a1 = eve::floor(ra1);
  using e_t =  eve::element_type_t<T>;
  e_t p = 97;
  TTS_ULP_EQUAL(mul[mod = p](a0, a1), eve::rem(a0*a1, p), 0.5);
};

//==================================================================================================
//==  mul modular tests
//==================================================================================================
TTS_CASE_WITH("Check behavior of mul mod on wide",
              eve::test::simd::ieee_reals,
              tts::randoms(0, 96),
                            tts::randoms(0, 96)
             )
  <typename T>(T const& ra0, T const& ra1)
{
  using eve::mul;
  using eve::mod;
  auto a0 = eve::floor(ra0);
  auto a1 = eve::floor(ra1);
  using e_t =  eve::element_type_t<T>;
  e_t p = 97;
  auto rem = [p](auto x){
    while (true)
    {
      auto t = x >= p;
      if (eve::none(t)) return x;
      x = eve::sub[t](x, p);
    }
  };
  TTS_ULP_EQUAL(mul[mod = p](a0, a1), rem(a0*a1), 0.5);
};

//==================================================================================================
//==  conditional mul tests on simd
//==================================================================================================
constexpr auto mini = []<typename T>(eve::as<T> const&)
{ return std::is_signed_v<eve::element_type_t<T>> ? -128 : 0; };

TTS_CASE_WITH("Check behavior of mul on signed types",
              eve::test::simd::signed_types,
              tts::randoms(tts::constant(mini), 127),
                            tts::randoms(tts::constant(mini), 127),
                            tts::randoms(tts::constant(mini), 127))
  <typename T>(T const& a0, T const& a1, T const& a2)
{
  using eve::mul;
  using eve::saturated;
  TTS_EQUAL(mul[a2 > T(64)](a0, a1),
            tts::map([](auto e, auto f, auto g) { return g > 64 ? mul(e, f) : e; }, a0, a1, a2));
  TTS_EQUAL(
    mul[saturated][a2 > T(64)](a0, a1),
    tts::map([](auto e, auto f, auto g) { return g > 64 ? mul[saturated](e, f) : e; }, a0, a1, a2));
};


//==================================================================================================
// Tests for masked mul
//==================================================================================================
TTS_CASE_WITH("Check behavior of eve::mul[mask](eve::wide)",
              eve::test::simd::ieee_reals_wf16,
              tts::randoms(eve::valmin, eve::valmax),
                            tts::randoms(eve::valmin, eve::valmax),
                            tts::logicals(0, 3))
  <typename T, typename M>(T const& a0,
                           T const& a1,
                           M const& mask)
{
  TTS_IEEE_EQUAL(eve::mul[mask](a0, a1),
                 eve::if_else(mask, eve::mul(a0, a1), a0));
  TTS_IEEE_EQUAL(eve::mul[eve::if_(mask).else_(100)](a0, a1), eve::if_else(mask, eve::mul(a0, a1), T(100)));
  TTS_IEEE_EQUAL(eve::mul[mask][eve::lower](a0, a1), eve::if_else(mask, eve::mul[eve::lower](a0, a1), a0));
  TTS_IEEE_EQUAL(eve::mul[eve::if_(mask).else_(100)][eve::upper](a0, a1), eve::if_else(mask, eve::mul[eve::upper](a0, a1), T(100)));

  T n = eve::next(T(1));
  TTS_IEEE_EQUAL(eve::mul[eve::lower](n, n), eve::next(n));
  TTS_IEEE_EQUAL(eve::mul[eve::upper](n, n), eve::next(eve::next(n)));
};

TTS_CASE_WITH("Check behavior of mul kahan on wide",
              eve::test::simd::ieee_reals,
              tts::randoms(tts::constant(minus_cubic_root_of_valmax), tts::constant(cubic_root_of_valmax)),
                            tts::randoms(tts::constant(minus_cubic_root_of_valmax), tts::constant(cubic_root_of_valmax)),
                            tts::randoms(tts::constant(minus_cubic_root_of_valmax), tts::constant(cubic_root_of_valmax)))
<typename T>(T const& a0, T const& a1,  T const&a2)
{
  using eve::mul;
  using eve::widen;
  using eve::kahan;
  using eve::as;
  if constexpr(sizeof(eve::element_type_t<T>) < 8)
    TTS_ULP_EQUAL(mul[kahan](a0, a1, a2), eve::downgrade(mul[widen](a0, a1, a2)), 0.5);

};
