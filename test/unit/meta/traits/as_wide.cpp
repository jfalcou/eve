//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"
#include <eve/logical.hpp>
#include <eve/wide.hpp>

TTS_CASE_TPL("Check as_wide on scalar", tts::arithmetic_types)
<typename T>(::tts::type<T>)
{
  using eve::as_wide_t;
  using eve::logical;
  using eve::lanes_t;
  using eve::wide;

  TTS_TYPE_IS ( (as_wide_t<T, 4>)          , (wide<T,4>          ) );
  TTS_TYPE_IS ( (as_wide_t<logical<T>, 4>) , (logical<wide<T,4>> ) );
  TTS_TYPE_IS ( (as_wide_t<kumi::tuple<T,int,float>, 4>)
              , (wide<kumi::tuple<T,int,float>,4> )
              );
};

TTS_CASE_TPL("Check as_wide on wide", tts::arithmetic_types)
<typename T>(::tts::type<T>)
{
  using eve::as_wide_t;
  using eve::logical;
  using eve::lanes_t;
  using eve::wide;

  TTS_TYPE_IS((as_wide_t<wide<T,8>, 4>)          , (wide<T,4>          ) );
  TTS_TYPE_IS((as_wide_t<logical<wide<T,8>>, 4>) , (logical<wide<T,4>> ) );
  TTS_TYPE_IS ( (as_wide_t<wide<kumi::tuple<T,int,float>>, 4>)
              , (wide<kumi::tuple<T,int,float>,4> )
              );
};

template<typename T>
concept has_as_wide = requires { typename eve::as_wide_t<T, 4>; };

TTS_CASE("eve::as_wide does not instantiate its result")
{
  TTS_CONSTEXPR_EXPECT(has_as_wide<float const>);
  TTS_CONSTEXPR_EXPECT(has_as_wide<float>);
  TTS_CONSTEXPR_EXPECT_NOT(has_as_wide<void>);
};
