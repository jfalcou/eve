//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#include "test.hpp"

#include <eve/module/core.hpp>

namespace
{
TTS_CASE_TPL("Check one_of", eve::test::simd::all_types)
<typename T>(tts::type<T>)
{
  using e_t = eve::element_type_t<T>;

  T x {[](auto i, auto c) { return static_cast<e_t>(i - c / 2); }};

  TTS_EQUAL(eve::one_of<(e_t)0>(x), x == (e_t)0);
  TTS_EQUAL((eve::one_of<(e_t)0, (e_t)1, (e_t)17>(x)),
            (x == (e_t)0) || (x == (e_t)1) || (x == (e_t)17));
  TTS_EQUAL((eve::one_of<(e_t)-1, (e_t)-2>(x)), (x == (e_t)-1) || (x == (e_t)-2));
  TTS_EQUAL(eve::one_of<>(x), eve::logical<T> {false});
  TTS_EQUAL((eve::is_one_of<(e_t)2, (e_t)3>(x)), (x == (e_t)2) || (x == (e_t)3));
};

TTS_CASE("Check one_of scalar")
{
  TTS_EXPECT_NOT((eve::one_of<1, 2>(3)));
  TTS_EXPECT((eve::one_of<1, 3>(3)));
  TTS_EXPECT_NOT((eve::one_of<>(3)));
};
}
