//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "unit/api/translation/common.hpp"

using char_translation_t = eve::_::conditional_t<std::is_signed_v<char>, std::int8_t, std::uint8_t>;

TTS_CASE("Plain char translates to the fixed width integer with its signedness")
{
  TTS_CONSTEXPR_EXPECT(eve::has_plain_translation<char>);
  TTS_CONSTEXPR_EXPECT((std::same_as<eve::translate_t<char>, char_translation_t>));
};

TTS_CASE("Plain char - load, store and compare")
{
  using W = eve::wide<char>;
  using L = eve::logical<eve::wide<char_translation_t, W::size()>>;

  alignas(eve::alignment_v<W>) std::array<char, 2 * W::size()> data{};
  for(std::size_t i = 0; i < data.size(); ++i) data[i] = static_cast<char>(i + 1);

  W expected([](auto i, auto) { return static_cast<char>(i + 1); });
  W shifted([](auto i, auto) { return static_cast<char>(i + 2); });

  W aligned   = eve::load(eve::as_aligned(data.data(), eve::lanes<W::size()>));
  W unaligned = eve::load(data.data() + 1);

  TTS_EQUAL(aligned, expected);
  TTS_EQUAL(unaligned, shifted);

  TTS_EXPECT((std::same_as<decltype(aligned == expected), L>));
  TTS_EXPECT(eve::all(aligned == expected));
  TTS_EXPECT(eve::none(aligned == unaligned));

  std::array<char, 2 * W::size()> out{};
  eve::store(aligned, out.data());
  eve::store(unaligned, out.data() + W::size());

  for(std::size_t i = 0; i < W::size(); ++i)
  {
    TTS_EQUAL(out[i], static_cast<char>(i + 1));
    TTS_EQUAL(out[i + W::size()], static_cast<char>(i + 2));
  }
};

TTS_CASE("Plain char - comparisons follow the signedness of char")
{
  eve::wide<char> minus_one(static_cast<char>(-1));
  eve::wide<char> one(static_cast<char>(1));

  TTS_EQUAL(eve::all(minus_one < one), std::is_signed_v<char>);
};
