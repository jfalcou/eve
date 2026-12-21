//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/traits/common_compatible.hpp>
#include <eve/wide.hpp>

template<typename... Ts>
concept has_common_compatible = requires { typename eve::common_compatible_t<Ts...>; };

using f4 = eve::wide<float, 4>;
using f8 = eve::wide<float, 8>;

TTS_CASE("eve::common_compatible, scalars and wides")
{
  TTS_TYPE_IS((eve::common_compatible_t<float>), float);
  TTS_TYPE_IS((eve::common_compatible_t<void>), void);
  TTS_TYPE_IS((eve::common_compatible_t<float, float>), float);
  TTS_TYPE_IS((eve::common_compatible_t<int, f4>), f4);
  TTS_TYPE_IS((eve::common_compatible_t<f4, int, f4>), f4);

  TTS_CONSTEXPR_EXPECT_NOT((has_common_compatible<>));
  TTS_CONSTEXPR_EXPECT_NOT((has_common_compatible<int, float>));
  TTS_CONSTEXPR_EXPECT_NOT((has_common_compatible<f4, f8>));
  TTS_CONSTEXPR_EXPECT_NOT((has_common_compatible<void, void>));
};

TTS_CASE("eve::common_compatible, long lists")
{
  TTS_TYPE_IS((eve::common_compatible_t<int, int, int, int, int, int, int, int, f4>), f4);
  TTS_TYPE_IS((eve::common_compatible_t<int, int, int, int, int, int, int, int, int, f4, int>), f4);

  TTS_CONSTEXPR_EXPECT_NOT((has_common_compatible<int, int, int, int, int, int, int, int, f4, f8>));
  TTS_CONSTEXPR_EXPECT_NOT((has_common_compatible<int, int, int, int, int, int, int, int, float>));
};
