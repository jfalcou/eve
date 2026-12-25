//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "unit/module/core/bit_test.hpp"

//==================================================================================================
// Types tests
//==================================================================================================
TTS_CASE_TPL("Check return types of eve::bit_and(scalar)", eve::test::scalar::all_types_wf16)
<typename T>(tts::type<T>)
{
  bit_test_scalar_return_type<T>(eve::bit_and);
};

TTS_CASE_TPL("Check return types of eve::bit_and(simd)", eve::test::simd::all_types_wf16)
<typename T>(tts::type<T>)
{
  bit_test_simd_return_type<T>(eve::bit_and);
};

//==================================================================================================
//  bit_and tests
//==================================================================================================
TTS_CASE_WITH("Check behavior of eve::bit_and",
              eve::test::simd::all_types_wf16,
              tts::randoms(eve::valmin, eve::valmax),
                            tts::randoms(eve::valmin, eve::valmax),
                            tts::randoms(eve::valmin, eve::valmax))
<typename T>(T a, T b, T c)
{
  bit_test_simd(eve::bit_and, [](auto e, auto f, auto... g) -> decltype(e) { return ((e & f) & ... & g); }, a, b, c);
};

TTS_CASE_TPL("eve::bit_and computes the bitwise AND of fewer scalars than a register has lanes, of as many, and of more",
             eve::test::scalar::all_types_wf16)
<typename T>(tts::type<T>)
{
  bit_test_scalar_register<T>(eve::bit_and, [](auto e, auto f, auto... g) -> decltype(e) { return ((e & f) & ... & g); });
};
