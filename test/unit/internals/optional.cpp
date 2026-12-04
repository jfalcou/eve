//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#include "test.hpp"

#include <eve/detail/optional.hpp>

#include <array>

TTS_CASE("eve::_::optional construction")
{
  constexpr eve::_::optional<int> empty;
  constexpr eve::_::optional<int> null = eve::_::nullopt;
  constexpr eve::_::optional<int> std_null = std::nullopt;
  constexpr eve::_::optional<int> full = 3;

  TTS_CONSTEXPR_EXPECT_NOT(empty);
  TTS_CONSTEXPR_EXPECT_NOT(empty.has_value());
  TTS_CONSTEXPR_EXPECT_NOT(null);
  TTS_CONSTEXPR_EXPECT_NOT(std_null);
  TTS_CONSTEXPR_EXPECT(full);
  TTS_CONSTEXPR_EXPECT(full.has_value());
  TTS_CONSTEXPR_EQUAL(*full, 3);
  TTS_CONSTEXPR_EQUAL(full.value(), 3);

  constexpr eve::_::optional deduced = std::array {1, 2};
  TTS_TYPE_IS(decltype(deduced), (eve::_::optional<std::array<int, 2>> const));
  TTS_CONSTEXPR_EQUAL(deduced->size(), 2u);
  TTS_CONSTEXPR_EQUAL(deduced->at(1), 2);
};

TTS_CASE("eve::_::optional value_or and comparisons")
{
  constexpr eve::_::optional<int> empty;
  constexpr eve::_::optional<int> full = 3;

  TTS_CONSTEXPR_EQUAL(empty.value_or(-1), -1);
  TTS_CONSTEXPR_EQUAL(full.value_or(-1), 3);

  TTS_CONSTEXPR_EXPECT(empty == eve::_::nullopt);
  TTS_CONSTEXPR_EXPECT(empty == std::nullopt);
  TTS_CONSTEXPR_EXPECT(full != std::nullopt);
  TTS_CONSTEXPR_EXPECT(full == 3);
  TTS_CONSTEXPR_EXPECT(empty < full);
};

TTS_CASE("eve::_::optional assignment")
{
  constexpr auto assign = [](bool engage)
  {
    eve::_::optional<std::array<int, 2>> res;
    if( engage ) res = std::array {4, 5};
    return res;
  };

  constexpr auto reset = []
  {
    eve::_::optional<int> res = 1;
    res                       = eve::_::nullopt;
    return res;
  };

  constexpr auto std_reset = []
  {
    eve::_::optional<int> res = 1;
    res                       = std::nullopt;
    return res;
  };

  constexpr auto modify = []
  {
    eve::_::optional<std::array<int, 2>> res = std::array {1, 2};
    (*res)[0]                                = 7;
    res->at(1)                               = 8;
    return res;
  };

  TTS_CONSTEXPR_EXPECT_NOT(assign(false));
  TTS_CONSTEXPR_EQUAL(*assign(true), (std::array {4, 5}));
  TTS_CONSTEXPR_EXPECT_NOT(reset());
  TTS_CONSTEXPR_EXPECT_NOT(std_reset());
  TTS_CONSTEXPR_EQUAL(*modify(), (std::array {7, 8}));
};
