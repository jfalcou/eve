//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/module/core.hpp>

#include <utility>

//==================================================================================================
// arithmetic types
//==================================================================================================
TTS_CASE_WITH("Check eve::lookup behavior on arithmetic wide",
              eve::test::simd::all_types,
              tts::ramp(1), tts::logicals(1, 2))
<typename T, typename L>(T data, L logical_data)
{
  using i_t = eve::as_integer_t<T>;
  using v_t = eve::element_type_t<T>;

  T   ref {[](auto i, auto c) { return static_cast<v_t>(c - i); }};
  L   lref {[=](auto i, auto c) { return logical_data.get(c - i - 1); }};
  i_t indexes {[](auto i, auto c) { return c - i - 1; }};

  TTS_EQUAL(eve::lookup(data, indexes), ref);
  TTS_EQUAL(eve::lookup(logical_data, indexes), lref);
};

TTS_CASE_TPL("eve::lookup on a 512-bit wide returns the element each index lane selects",
             tts::types<eve::wide<std::int8_t, 64>,
                        eve::wide<std::uint16_t, 32>,
                        eve::wide<float, 16>,
                        eve::wide<double, 8>>)
<typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;
  using i_t = eve::as_integer_t<T, signed>;

  T   data {[](auto i, auto) { return static_cast<v_t>(i + 1); }};
  i_t reversed {[](auto i, auto c) { return i % 3 ? c - i - 1 : -1; }};
  i_t swapped {[](auto i, auto c) { return i % 3 == 1 ? -1 : (i + c / 2) % c; }};

  auto ref = [&](i_t idx)
  { return T {[&](auto i, auto) { return idx.get(i) < 0 ? v_t {} : data.get(idx.get(i)); }}; };

  TTS_EQUAL(eve::lookup(data, reversed), ref(reversed));
  TTS_EQUAL(eve::lookup(data, swapped), ref(swapped));
};

template<typename T> using tuple_t = kumi::tuple<std::int8_t, T, double>;

//==================================================================================================
// product types
//==================================================================================================
TTS_CASE_TPL("Check eve::lookup behavior on product type wide", eve::test::scalar::all_types)
<typename T>(tts::type<T>)
{
  using s_t = tuple_t<T>;
  using w_t = eve::wide<tuple_t<T>, 4>;
  using i_t = eve::wide<short, w_t::size()>;

  i_t indexes {[](auto i, auto c) { return i % 2 ? i : c - i - 1; }};

  w_t data = [](auto i, auto) {
    return s_t {static_cast<std::int8_t>('a' + i), static_cast<T>(i + 1), 1.5 * (1 + i)};
  };

  w_t ref = [&data, indexes](auto i, auto) { return data.get(indexes.get(i)); };

  TTS_EQUAL(eve::lookup(data, indexes), ref);
};
