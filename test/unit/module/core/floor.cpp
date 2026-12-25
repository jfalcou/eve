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

#include <cmath>

#include <type_traits>

//==================================================================================================
// Types tests
//==================================================================================================
TTS_CASE_TPL("Check return types of floor", eve::test::simd::all_types_wf16)
<typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;

  TTS_EXPR_IS(eve::floor(T()), T);
  TTS_EXPR_IS(eve::floor(v_t()), v_t);
  if constexpr(eve::floating_value<T>)
  {
    TTS_EXPR_IS(eve::floor(T(), eve::as<signed>()), (eve::as_integer_t<T, signed>));
    TTS_EXPR_IS(eve::floor(v_t(), eve::as<signed>()), (eve::as_integer_t<v_t, signed>));
    TTS_EXPR_IS(eve::floor(T(), eve::as<unsigned>()), (eve::as_integer_t<T, unsigned>));
    TTS_EXPR_IS(eve::floor(v_t(), eve::as<unsigned>()), (eve::as_integer_t<v_t, unsigned>));
    TTS_EXPR_IS(eve::floor[eve::almost](T()), T);
    TTS_EXPR_IS(eve::floor[eve::almost](v_t()), v_t);
  }
};

//==================================================================================================
// almost tests
//==================================================================================================
TTS_CASE_TPL("Check  with particular values", eve::test::simd::ieee_reals_wf16)
<typename T>(tts::type<T>)
{
  TTS_EQUAL(eve::floor(static_cast<T>(-1.3)), T(-2));
  TTS_EQUAL(eve::floor(static_cast<T>(-1.5)), T(-2));
  TTS_EQUAL(eve::floor(static_cast<T>(-1.6)), T(-2));
  TTS_EQUAL(eve::floor(static_cast<T>(1.3)), T(1));
  TTS_EQUAL(eve::floor(static_cast<T>(1.5)), T(1));
  TTS_EQUAL(eve::floor(static_cast<T>(1.6)), T(1));

  TTS_EQUAL(eve::floor[eve::almost](static_cast<T>(-1.3)), T(-2));
  TTS_EQUAL(eve::floor[eve::almost](static_cast<T>(-1.5)), T(-2));
  TTS_EQUAL(eve::floor[eve::almost](static_cast<T>(-1.6)), T(-2));
  TTS_EQUAL(eve::floor[eve::almost](static_cast<T>(1.3)), T(1));
  TTS_EQUAL(eve::floor[eve::almost](static_cast<T>(1.5)), T(1));
  TTS_EQUAL(eve::floor[eve::almost](static_cast<T>(1.6)), T(1));

  auto epsi = eve::eps(eve::as<T>());
  TTS_EQUAL(eve::floor[eve::almost](T(0)), T(0));
  TTS_EQUAL(eve::floor[eve::almost](-epsi), T(0));
  TTS_EQUAL(eve::floor[eve::almost]((-2 * epsi)), T(0));
  TTS_EQUAL(eve::floor[eve::almost]((-3 * epsi)), T(0));
  TTS_EQUAL(eve::floor[eve::almost]((-4 * epsi)), T(-1));

  TTS_EQUAL(eve::floor[eve::almost](T(1)), T(1));
  TTS_EQUAL(eve::floor[eve::almost]((T(1) - epsi)), T(1));
  TTS_EQUAL(eve::floor[eve::almost]((T(1) - 2 * epsi)), T(1));
  TTS_EQUAL(eve::floor[eve::almost]((T(1) - 3 * epsi)), T(1));
  TTS_EQUAL(eve::floor[eve::almost]((T(1) - 4 * epsi)), T(0));

  TTS_EQUAL(eve::floor[eve::almost](T(45)), T(45));
  TTS_EQUAL(eve::floor[eve::almost](45 * (T(1) - 2 * epsi)), T(45));
  if constexpr (std::same_as<eve::element_type_t<T>, eve::float16_t> && !eve::_::supports_fp16_native_type)
  {
    // computed as 45.0f16 * (1.0f16 - 3.0f16 * (std::nextafter(1.0f16, 2.0f16) - 1.0f16))
    TTS_EQUAL(eve::floor[eve::almost](T{ 0x1.67p+5 }), T(45));
  }
  else
  {
    TTS_EQUAL(eve::floor[eve::almost](45 * (T(1) - 3 * epsi)), T(45));
  }
  TTS_EQUAL(eve::floor[eve::almost](45 * (T(1) - 4 * epsi)), T(44));

  //TODO: enable for float16 once prev is supported
  if constexpr (!std::same_as<eve::element_type_t<T>, eve::float16_t>)
  {
    TTS_EQUAL(eve::floor[eve::almost](T(1)), T(1));
    TTS_EQUAL(eve::floor[eve::almost](eve::prev(T(1), 1)), T(1));
    TTS_EQUAL(eve::floor[eve::almost](eve::prev(T(1), 2)), T(1));
    TTS_EQUAL(eve::floor[eve::almost](eve::prev(T(1), 3)), T(1));
    TTS_EQUAL(eve::floor[eve::almost](eve::prev(T(1), 10)), T(0));

    TTS_EQUAL(eve::floor[eve::almost = 3](T(45)), T(45));
    TTS_EQUAL(eve::floor[eve::almost = 3](eve::prev(T(45), 1)), T(45));
    TTS_EQUAL(eve::floor[eve::almost = 3](eve::prev(T(45), 2)), T(45));
    TTS_EQUAL(eve::floor[eve::almost = 3](eve::prev(T(45), 3)), T(45));
    TTS_EQUAL(eve::floor[eve::almost = 3](eve::prev(T(45), 4)), T(44));

    TTS_EQUAL(eve::floor[eve::almost = 3](T(-45)), T(-45));
    TTS_EQUAL(eve::floor[eve::almost = 3](eve::prev(T(-45), 1)), T(-45));
    TTS_EQUAL(eve::floor[eve::almost = 3](eve::prev(T(-45), 2)), T(-45));
    TTS_EQUAL(eve::floor[eve::almost = 3](eve::prev(T(-45), 3)), T(-45));
    TTS_EQUAL(eve::floor[eve::almost = 3](eve::prev(T(-45), 4)), T(-46));
  }
};

TTS_CASE_TPL("floor returns a scalar of magnitude maxflint or more unchanged",
             eve::test::scalar::ieee_reals)
<typename T>(tts::type<T>)
{
  TTS_EQUAL(eve::floor(eve::valmax(eve::as<T>())), eve::valmax(eve::as<T>()));
  TTS_EQUAL(eve::floor(eve::valmin(eve::as<T>())), eve::valmin(eve::as<T>()));
  TTS_EQUAL(eve::floor(-eve::maxflint(eve::as<T>())), -eve::maxflint(eve::as<T>()));
};

//==================================================================================================
// floor(simd)  tests
//==================================================================================================
constexpr auto mini = tts::constant([]<typename T>(eve::as<T>) { return eve::signed_value<T> ? -50 : 0; });

TTS_CASE_WITH("Check behavior of floor(wide)",
              eve::test::simd::all_types_wf16,
              tts::randoms(mini, +50))
<typename T>(T const& a0)
{
  using wi_t  = eve::as_integer_t<T>;
  using uwi_t = eve::as_integer_t<T, unsigned>;
  using v_t   = eve::element_type_t<T>;
  using i_t   = eve::as_integer_t<v_t>;
  using ui_t  = eve::as_integer_t<v_t, unsigned>;
  if constexpr( eve::floating_value<T> )
  {
    TTS_EQUAL(eve::floor(a0), tts::map([&](auto e) -> v_t { return v_t(std_floor(e)); }, a0));

    TTS_EQUAL(eve::floor(a0, eve::as<int>()),
              wi_t([&](auto i, auto) { return i_t(std_floor(a0.get(i))); }));
    TTS_EQUAL(eve::floor(eve::abs(a0), eve::as<unsigned int>()),
              uwi_t([&](auto i, auto) { return ui_t(std_floor(std_abs(a0.get(i)))); }));
  }
  else { TTS_EQUAL(eve::floor(a0), a0); }
};


//==================================================================================================
// Tests for masked floor
//==================================================================================================
TTS_CASE_WITH("Check behavior of eve::masked(eve::floor)(eve::wide)",
              eve::test::simd::ieee_reals_wf16,
              tts::randoms(eve::valmin, eve::valmax),
              tts::logicals(0, 3))
<typename T, typename M>(T const& a0,
                         M const& mask)
{
  TTS_IEEE_EQUAL(eve::floor[mask](a0),
            eve::if_else(mask, eve::floor(a0), a0));
};

TTS_CASE_WITH("eve::floor applies a mask of another element type",
              eve::test::simd::ieee_reals_wf16,
              tts::randoms(-1000., 1000.))
<typename T>(T const& a0)
{
  eve::logical<eve::wide<double, eve::width_v<T>>> m {[](auto i, auto) { return i % 2 == 0; }};
  TTS_IEEE_EQUAL(eve::floor[m](a0), eve::if_else(m, eve::floor(a0), a0));
};
