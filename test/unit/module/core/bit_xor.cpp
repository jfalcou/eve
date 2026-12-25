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
TTS_CASE_TPL("Check return types of eve::bit_xor(scalar)", eve::test::scalar::all_types_wf16)
<typename T>(tts::type<T>)
{
  bit_test_scalar_return_type<T>(eve::bit_xor);
};

TTS_CASE_TPL("Check return types of eve::bit_xor(simd)", eve::test::simd::all_types_wf16)
<typename T>(tts::type<T>)
{
  bit_test_simd_return_type<T>(eve::bit_xor);
};

//==================================================================================================
//  bit_xor tests
//==================================================================================================
TTS_CASE_WITH("Check behavior of eve::bit_xor",
              eve::test::simd::all_types_wf16,
              tts::randoms(eve::valmin, eve::valmax),
                            tts::randoms(eve::valmin, eve::valmax),
                            tts::randoms(eve::valmin, eve::valmax))
<typename T>(T a, T b, T c)
{
  bit_test_simd(eve::bit_xor, [](auto e, auto f, auto... g) -> decltype(e) { return ((e ^ f) ^ ... ^ g); }, a, b, c);
};

TTS_CASE_TPL("eve::bit_xor computes the bitwise XOR of fewer scalars than a register has lanes, of as many, and of more",
             eve::test::scalar::all_types_wf16)
<typename T>(tts::type<T>)
{
  bit_test_scalar_register<T>(eve::bit_xor, [](auto e, auto f, auto... g) -> decltype(e) { return ((e ^ f) ^ ... ^ g); });
};
