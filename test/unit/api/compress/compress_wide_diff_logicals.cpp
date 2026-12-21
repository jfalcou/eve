//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "compress_test.hpp"
#include <eve/module/core.hpp>

TTS_CASE_WITH("Check compress wide diff logicals",
              simd_types_for_compress<eve::test::simd::all_types>,
              tts::ramp(1))
<typename T> (T data)
{
  smaller_test_for<eve::logical<eve::wide<std::uint8_t,  T::size()>>>(data);
  smaller_test_for<eve::logical<eve::wide<std::uint16_t, T::size()>>>(data);
  smaller_test_for<eve::logical<eve::wide<std::uint32_t, T::size()>>>(data);
  smaller_test_for<eve::logical<eve::wide<std::uint64_t, T::size()>>>(data);

  // rvv tests are too slow
  if constexpr( !(eve::current_api >= eve::rvv) )
  {
    smaller_test_for<eve::logical<eve::wide<eve::float16_t, T::size()>>>(data);
  }
};
