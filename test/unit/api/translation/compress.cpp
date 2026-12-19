//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "unit/api/translation/common.hpp"

template<typename W, typename E>
void check_compress(tts::type<W>, tts::type<E>)
{
  using WE = eve::wide<E, eve::lanes<W::size()>>;

  W    nums = eve::iota(eve::as<W>{});
  auto es   = eve::bit_cast(nums, eve::as<WE> {});

  auto const check = [](auto actual, auto expected)
  {
    TTS_TYPE_IS(decltype(actual), (eve::compress_result_for<WE>));

    auto const check_chunk = [](auto a, auto e)
    {
      auto [a_part, a_count] = a;
      auto [e_part, e_count] = e;
      auto a_nums = eve::bit_cast(a_part, eve::as(e_part));

      TTS_EQUAL(a_count, e_count);
      for( std::ptrdiff_t i = 0; i != e_count; ++i ) TTS_EQUAL(a_nums.get(i), e_part.get(i));
    };
    kumi::for_each(check_chunk, actual, expected);
  };

  for( int step : {1, 2, 3} )
  {
    eve::logical<W> mask {[=](int i, int) { return i % step == 0; }};

    check(eve::compress(es, mask), eve::compress(nums, mask));
    check(eve::compress[eve::ignore_first(1)](es, mask), eve::compress[eve::ignore_first(1)](nums, mask));
    check(eve::compress[eve::ignore_all](es, mask), eve::compress[eve::ignore_all](nums, mask));
  }
}

TTS_CASE_TPL("Translatable - compress", eve::test::simd::all_types)
<typename W>(tts::type<W>)
{
  using T = eve::element_type_t<W>;

  if constexpr (std::integral<T>)
  {
    enum class E : T {};
    check_compress(tts::type<W>{}, tts::type<E>{});
  }

  check_compress(tts::type<W>{}, tts::type<BaseStruct<T>>{});
};
