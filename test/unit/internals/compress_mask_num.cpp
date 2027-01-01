//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"
#include "unit/ignores_test.hpp"

#include <eve/module/core/compress/detail/compress_mask_num.hpp>

#include <array>

namespace
{
template<std::ptrdiff_t G> kumi::tuple<int, int> expected_chunk(auto mask, std::ptrdiff_t chunk)
{
  constexpr auto weights = []
  {
    if constexpr( G == 4 ) return std::array {1, 2, 4, 0};
    else                   return std::array {1, 1, 3, 3, 9, 9, 0, 0};
  }();

  int num = 0, count = 0;
  for( std::ptrdiff_t i = 0; i != G; ++i )
  {
    if( !mask.get(chunk * G + i) ) continue;
    num += weights[i];
    ++count;
  }
  return {num, count};
}

template<std::ptrdiff_t G, typename L> void compress_mask_num_test(L mask)
{
  test_ignores_for<L::size()>(
      [&](auto ignore)
      {
        L mask_with_ignore = mask && ignore.mask(eve::as(mask));

        kumi::for_each_index(
            [&](auto chunk, auto actual)
            {
              auto [actual_num, actual_count]     = actual;
              auto [expected_num, expected_count] = expected_chunk<G>(mask_with_ignore, chunk);
              TTS_EQUAL(actual_num, expected_num) << mask << ignore;
              TTS_EQUAL(actual_count, expected_count) << mask << ignore;
            },
            eve::_::compress_mask_num[ignore](mask, eve::lanes<G>));
      });
}
}

TTS_CASE_WITH("compress_mask_num", eve::test::simd::all_types, tts::random_logicals {})
<typename L>(L mask)
{
  // compress is native here and never uses compress_mask_num
  if constexpr( eve::current_api >= eve::avx512 || eve::current_api >= eve::sve
                || eve::current_api >= eve::rvv )
  {
    TTS_PASS("compress_mask_num is not used on this platform");
  }
  else
  {
    if constexpr( L::size() < 4  ) TTS_PASS("compress_mask_num needs at least 4 elements");
    if constexpr( L::size() >= 4 ) compress_mask_num_test<4>(mask);
    if constexpr( L::size() >= 8 ) compress_mask_num_test<8>(mask);
  }
};
