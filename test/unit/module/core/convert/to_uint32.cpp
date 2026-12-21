//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#include "test.hpp"

#include <eve/module/core.hpp>

#include <cmath>
#include <type_traits>

//==================================================================================================
// Types tests
//==================================================================================================
TTS_CASE_TPL("Check eve::convert return type", eve::test::simd::all_types_wf16)
<typename T>(tts::type<T>)
{
  using t_t = eve::wide<std::uint32_t, T::size()>;

  TTS_EXPR_IS(eve::convert(T(), eve::as<std::uint32_t>()), t_t);
  TTS_EXPR_IS(eve::convert[eve::saturated](T(), eve::as<std::uint32_t>()), t_t);
};

//==================================================================================================
// Value tests
//==================================================================================================
TTS_CASE_TPL("Check eve::convert arithmetic behavior", eve::test::simd::all_types_wf16)
<typename T>(tts::type<T>)
{
  using t_t          = eve::wide<std::uint32_t, T::size()>;
  using v_t          = eve::element_type_t<T>;
  constexpr auto tgt = eve::as<std::uint32_t>();

  TTS_EQUAL(eve::convert((T(0)), tgt), static_cast<t_t>(0));
  TTS_EQUAL(eve::convert((T(42.69)), tgt), static_cast<t_t>(v_t(42.69)));

  if constexpr( eve::integral_value<T> && sizeof(T) < sizeof(std::uint32_t) )
  {
    // with floating value this test produces undefined behaviour
    TTS_EQUAL(eve::convert(eve::valmin(eve::as<T>()), tgt),
              static_cast<t_t>(eve::valmin(eve::as<v_t>())));
    TTS_EQUAL(eve::convert(eve::valmax(eve::as<T>()), tgt),
              static_cast<t_t>(eve::valmax(eve::as<v_t>())));
  }
};

TTS_CASE_TPL("Check saturated eve::convert arithmetic behavior", eve::test::simd::all_types_wf16)
<typename T>(tts::type<T>)
{
  using t_t          = eve::wide<std::uint32_t, T::size()>;
  using v_t          = eve::element_type_t<T>;
  constexpr auto tgt = eve::as<std::uint32_t>();

  if constexpr( eve::signed_value<T> )
  {
    TTS_EQUAL(eve::convert[eve::saturated]((T(-42.69)), tgt), static_cast<t_t>(0));
  }

  TTS_EQUAL(eve::convert[eve::saturated](eve::valmin(eve::as<T>()), tgt), static_cast<t_t>(0));
  TTS_EQUAL(eve::convert[eve::saturated]((T(0)), tgt), static_cast<t_t>(0));
  TTS_EQUAL(eve::convert[eve::saturated]((T(42.69)), tgt), static_cast<t_t>(v_t(42.69)));

  if constexpr (eve::floating_value<T> && (sizeof(v_t) > 2))
  {
    TTS_EQUAL(eve::convert[eve::saturated](eve::valmax(eve::as<T>()), tgt),
              eve::valmax(eve::as<t_t>()));
  }
  else
  {
    TTS_EQUAL(eve::convert[eve::saturated](eve::valmax(eve::as<T>()), tgt),
              static_cast<t_t>(eve::valmax(eve::as<v_t>())));
  }
};

TTS_CASE_TPL("Check eve::convert logical behavior", eve::test::simd::all_types_wf16)
<typename T>(tts::type<T>)
{
  using t_t          = eve::logical<eve::wide<std::uint32_t, T::size()>>;
  constexpr auto tgt = eve::as<eve::logical<std::uint32_t>>();

  TTS_EQUAL(eve::convert(eve::logical<T>(true), tgt), t_t(true));
  TTS_EQUAL(eve::convert(eve::logical<T>(false), tgt), t_t(false));

  eve::logical<T> mixed([](auto i, auto) { return i % 2 == 0; });
  t_t             ref([](auto i, auto) { return i % 2 == 0; });

  TTS_EQUAL(eve::convert(mixed, tgt), ref);
};

TTS_CASE("Check eve::convert of float above 2^31")
{
  constexpr auto tgt = eve::as<std::uint32_t>();

  for( int k = 0; k < 256; k += eve::wide<float>::size() )
  {
    eve::wide<float> x {[k](auto i, auto) { return std::ldexp(k + i + 0.5f, 24); }};
    TTS_EQUAL(eve::convert(x, tgt),
              tts::map([](auto e) { return static_cast<std::uint32_t>(e); }, x));
  }

  TTS_EQUAL(eve::convert(eve::wide<float>(0x1.fffffep30f), tgt),
            eve::wide<std::uint32_t>(0x7FFFFF80U));
  TTS_EQUAL(eve::convert(eve::wide<float>(0x1p31f), tgt), eve::wide<std::uint32_t>(0x80000000U));
  TTS_EQUAL(eve::convert(eve::wide<float>(0x1.fffffep31f), tgt),
            eve::wide<std::uint32_t>(0xFFFFFF00U));
};

//==================================================================================================
// Lane order with distinct values
//==================================================================================================
TTS_CASE_WITH("Check eve::convert lane order", eve::test::simd::all_types_wf16,
              tts::randoms(0, 100))
<typename T>(T const& a0)
{
  constexpr auto tgt = eve::as<std::uint32_t>();
  TTS_EQUAL(eve::convert(a0, tgt), tts::map([](auto e) { return static_cast<std::uint32_t>(e); }, a0));
};

TTS_CASE_WITH("Check saturated eve::convert lane order", eve::test::simd::all_types_wf16,
              tts::randoms(eve::valmin, eve::valmax))
<typename T>(T const& a0)
{
  constexpr auto tgt = eve::as<std::uint32_t>();
  TTS_EQUAL(eve::convert[eve::saturated](a0, tgt),
            tts::map([tgt](auto e) { return eve::convert[eve::saturated](e, tgt); }, a0));
};
