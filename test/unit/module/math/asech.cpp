//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"
#include <eve/module/core.hpp>
#include <eve/module/math.hpp>

#include <cmath>

//==================================================================================================
// Types tests
//==================================================================================================
TTS_CASE_TPL("Check return types of asech", eve::test::simd::ieee_reals_wf16)
<typename T>(tts::type<T>)
{
  using v_t = eve::element_type_t<T>;

  TTS_EXPR_IS(eve::asech(T()), T);
  TTS_EXPR_IS(eve::asech(v_t()), v_t);
};

//==================================================================================================
// asech  tests
//==================================================================================================
TTS_CASE_WITH("Check behavior of asech on wide",
              eve::test::simd::ieee_reals_wf16,
              tts::randoms(0.01, 1.0),
              tts::randoms(0.99, 1.0))
<typename T>(T const& a0, T const& a1)
{
  using v_t = eve::element_type_t<T>;
  //TODO: check if ULP can be reduced when using fp16
  auto ref = [](auto e) -> v_t
  {
    auto x = static_cast<double>(e);
    auto t = (1.0 - x) / x;
    return static_cast<v_t>(std::log1p(t + std::sqrt(t * (t + 2.0))));
  };

  TTS_ULP_EQUAL(eve::asech(a0), tts::map(ref, a0), 5.5);
  TTS_ULP_EQUAL(eve::asech(a1), tts::map(ref, a1), 5.5);
};


//==================================================================================================
// Tests for masked asech
//==================================================================================================
TTS_CASE_WITH("Check behavior of eve::masked(eve::asech)(eve::wide)",
              eve::test::simd::ieee_reals_wf16,
              tts::randoms(eve::valmin, eve::valmax),
              tts::logicals(0, 3))
<typename T, typename M>(T const& a0,
                         M const& mask)
{
  TTS_IEEE_EQUAL(eve::asech[mask](a0),
            eve::if_else(mask, eve::asech(a0), a0));
};
