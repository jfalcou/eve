//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/module/core.hpp>

#include <cmath>

//==================================================================================================
// Types tests
//==================================================================================================
TTS_CASE_TPL("Check type of eve::spli_down_t", eve::test::simd::all_types_wf16)
<typename T>(tts::type<T>)
{
  constexpr auto lowerN = eve::integral_value<T> ? 1 : 2; 
  if constexpr(sizeof(eve::element_type_t<T>) > lowerN)
  {
    using d_t = eve::downgrade_t<T>;
    using r_t = decltype(eve::combine(d_t(), d_t()));
    TTS_EXPR_IS(eve::split_down_t<T>(),r_t );
  }
  else
    TTS_EXPR_IS(eve::split_down_t<T>(), T );
};

TTS_CASE("Check eve::downgrade_t and eve::upgrade_t type mappings")
{
  // down: halve the size, keep the sign
  TTS_TYPE_IS((eve::downgrade_t<eve::float16_t>),   eve::float16_t);
  TTS_TYPE_IS((eve::downgrade_t<float>),            eve::float16_t);
  TTS_TYPE_IS((eve::downgrade_t<double>),           float);
  TTS_TYPE_IS((eve::downgrade_t<char>),             char);
  TTS_TYPE_IS((eve::downgrade_t<std::int32_t>),     std::int16_t);
  TTS_TYPE_IS((eve::downgrade_t<std::int64_t>),     std::int32_t);
  TTS_TYPE_IS((eve::downgrade_t<std::uint32_t>),    std::uint16_t);
  TTS_TYPE_IS((eve::downgrade_t<std::uint64_t>),    std::uint32_t);

  // up: double the size, keep the sign
  TTS_TYPE_IS((eve::upgrade_t<eve::float16_t>),     float);
  TTS_TYPE_IS((eve::upgrade_t<float>),              double);
  TTS_TYPE_IS((eve::upgrade_t<double>),             double);
  TTS_TYPE_IS((eve::upgrade_t<std::int16_t>),       std::int32_t);
  TTS_TYPE_IS((eve::upgrade_t<std::int32_t>),       std::int64_t);
  TTS_TYPE_IS((eve::upgrade_t<std::uint16_t>),      std::uint32_t);
  TTS_TYPE_IS((eve::upgrade_t<std::uint32_t>),      std::uint64_t);

  // wide inputs keep their width
  TTS_TYPE_IS((eve::downgrade_t<eve::wide<double, 2>>),    (eve::wide<float, 2>));
  TTS_TYPE_IS((eve::upgrade_t<eve::wide<std::int16_t, 4>>), (eve::wide<std::int32_t, 4>));
};

TTS_CASE("Check eve::upgrade_if_t")
{
  using with_widen   = decltype(rbr::settings(eve::widen));
  using without_widen = decltype(rbr::settings());

  TTS_TYPE_IS((eve::upgrade_if_t<without_widen, float>), float);
  TTS_TYPE_IS((eve::upgrade_if_t<with_widen, float>),    double);

  // the upgraded type is only formed for values
  struct not_a_value {};
  TTS_TYPE_IS((eve::upgrade_if_t<without_widen, not_a_value>), not_a_value);
  TTS_TYPE_IS((eve::upgrade_if_t<with_widen, not_a_value>),    not_a_value);
};
