//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "unit/api/regular/shuffle_v2/shuffle_v2_test.hpp"

namespace
{

using eve::na_;
using eve::we_;

[[maybe_unused]] auto return5 = [](auto...) { return 5; };

template<typename T, std::ptrdiff_t N, std::ptrdiff_t G = 1, std::ptrdiff_t... I>
void
run2_any_api(eve::pattern_t<I...> p)
{
  shuffle_test::run2<T, N, G>(return5, p);
}

template<typename T, std::ptrdiff_t N, std::ptrdiff_t G = 1>
void
run2_any_api(eve::pattern_formula auto formula)
{
  run2_any_api<T, N, G>(eve::fix_pattern<N>(formula));
}

template<auto api, typename T, std::ptrdiff_t N, std::ptrdiff_t G = 1>
void
run2(auto pattern)
{
  if constexpr( shuffle_test::runs_on<api, T, N> ) { run2_any_api<T, N, G>(pattern); }
  else { TTS_PASS(""); }
}

TTS_CASE("wasm two-register shuffle with zeroed lanes has level 5")
{
  run2<eve::simd128, std::uint8_t, 16>(
      [](int i, int size) -> std::ptrdiff_t
      {
        if( i % 5 == 2 ) return na_;
        if( i == 7 ) return we_;
        return (i * 7 + 3) % (2 * size);
      });
  run2<eve::simd128, std::uint8_t, 8>(eve::pattern<9, na_, 4, 14, na_, 1, 12, 6>);
  run2<eve::simd128, std::uint16_t, 8>(eve::pattern<11, 2, na_, 7, 14, na_, 0, 9>);
  run2<eve::simd128, std::uint32_t, 4>(eve::pattern<7, na_, 5, 2>);
};

}
