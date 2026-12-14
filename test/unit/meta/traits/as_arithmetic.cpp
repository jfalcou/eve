//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/traits/as_arithmetic.hpp>
#include <eve/wide.hpp>

TTS_CASE("eve::as_arithmetic")
{
  using w_t = eve::wide<float, 4>;

  TTS_TYPE_IS(eve::as_arithmetic_t<bool>, bool);
  TTS_TYPE_IS(eve::as_arithmetic_t<float>, float);
  TTS_TYPE_IS(eve::as_arithmetic_t<eve::logical<float>>, float);
  TTS_TYPE_IS(eve::as_arithmetic_t<w_t>, w_t);
  TTS_TYPE_IS(eve::as_arithmetic_t<eve::logical<w_t>>, w_t);
  TTS_TYPE_IS(eve::as_arithmetic_t<void>, void);
};
