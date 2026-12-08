//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/detail/intrinsic_wrappers/x86/should_use_zmm.hpp>

TTS_CASE("should_use_zmm")
{
  using eve::_::should_use_zmm;

  if constexpr( !(eve::current_api >= eve::avx512) )
  {
    TTS_PASS("Only relevant on AVX-512");
  }
  else if constexpr( eve::x86_512_::avx512_default_64_bytes )
  {
    TTS_CONSTEXPR_EXPECT((should_use_zmm<eve::wide<std::uint8_t, 16>>));
    TTS_CONSTEXPR_EXPECT((should_use_zmm<eve::wide<double, 2>>));
    TTS_CONSTEXPR_EXPECT((should_use_zmm<eve::logical<eve::wide<float, 4>>>));
  }
  else
  {
    TTS_CONSTEXPR_EXPECT_NOT((should_use_zmm<eve::wide<std::uint8_t, 32>>));
    TTS_CONSTEXPR_EXPECT    ((should_use_zmm<eve::wide<std::uint8_t, 64>>));

    TTS_CONSTEXPR_EXPECT_NOT((should_use_zmm<eve::wide<double, 4>>));
    TTS_CONSTEXPR_EXPECT    ((should_use_zmm<eve::wide<double, 8>>));
    TTS_CONSTEXPR_EXPECT    ((should_use_zmm<eve::wide<double, 16>>));

    TTS_CONSTEXPR_EXPECT_NOT((should_use_zmm<eve::logical<eve::wide<float, 8>>>));
    TTS_CONSTEXPR_EXPECT    ((should_use_zmm<eve::logical<eve::wide<float, 16>>>));

    TTS_CONSTEXPR_EXPECT_NOT((should_use_zmm<eve::wide<kumi::tuple<std::uint8_t, float>, 8>>));
    TTS_CONSTEXPR_EXPECT    ((should_use_zmm<eve::wide<kumi::tuple<std::uint8_t, float>, 16>>));

    TTS_CONSTEXPR_EXPECT_NOT((should_use_zmm<eve::wide<std::uint8_t, 32>, eve::wide<double, 4>>));
    TTS_CONSTEXPR_EXPECT    ((should_use_zmm<eve::wide<std::uint8_t, 32>, eve::wide<double, 8>>));
  }
};
