//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/module/core/compress/detail/compress_mask_num.hpp>

#include <array>
#include <bit>
#include <cstdint>
#include <random>

namespace
{
template<std::ptrdiff_t G>
kumi::tuple<int, int> expected_chunk(std::uint32_t bits)
{
  constexpr auto weights = []
  {
    if constexpr( G == 4 ) return std::array {1, 2, 4, 0};
    else                   return std::array {1, 1, 3, 3, 9, 9, 0, 0};
  }();

  int num = 0, count = 0;
  for( int i = 0; i != G; ++i )
  {
    int bit = (bits >> i) & 1;
    num += bit * weights[i];
    count += bit;
  }
  return {num, count};
}

template<std::ptrdiff_t G, typename T, std::ptrdiff_t N>
void check(std::uint32_t bits, int skip_first, int skip_last, auto ignore)
{
  eve::logical<eve::wide<T, N>> mask([&](int i, int) { return ((bits >> i) & 1) != 0; });

  std::uint32_t kept = 0;
  for( int i = skip_first; i < N - skip_last; ++i ) kept |= bits & (1u << i);

  auto actual = eve::_::compress_mask_num[ignore](mask, eve::lanes<G>);

  kumi::for_each_index(
      [&](auto chunk, auto actual_chunk)
      {
        auto [actual_num, actual_count]     = actual_chunk;
        auto [expected_num, expected_count] = expected_chunk<G>(kept >> (chunk * G));
        TTS_EQUAL(actual_num, expected_num);
        TTS_EQUAL(actual_count, expected_count);
      },
      actual);
}

template<std::ptrdiff_t G, typename T, std::ptrdiff_t N>
void random_masks()
{
  // compress is native here and never uses compress_mask_num
  if constexpr( eve::current_api >= eve::avx512 || eve::current_api >= eve::sve
                || eve::current_api >= eve::rvv )
  {
    TTS_PASS("compress_mask_num is not used on this platform");
  }
  else
  {
    std::mt19937                    gen;
    std::uniform_int_distribution<> offset {0, N};

    for( int i = 0; i != 1000; ++i )
    {
      std::uint32_t bits  = gen();
      int           first = offset(gen);
      int           last  = std::uniform_int_distribution<> {0, static_cast<int>(N) - first}(gen);

      check<G, T, N>(bits, 0, 0, eve::ignore_none);
      check<G, T, N>(bits, N, 0, eve::ignore_all);
      check<G, T, N>(bits, first, 0, eve::ignore_first(first));
      check<G, T, N>(bits, 0, last, eve::ignore_last(last));
      check<G, T, N>(bits, first, last, eve::ignore_extrema(first, last));
    }
  }
}
}

TTS_CASE_TPL("compress_mask_num 4 elements", eve::test::scalar::all_types)
<typename T>(tts::type<T>) { random_masks<4, T, 4>(); };

TTS_CASE_TPL("compress_mask_num 8 elements", eve::test::scalar::all_types)
<typename T>(tts::type<T>) { random_masks<8, T, 8>(); };

TTS_CASE_TPL("compress_mask_num 16 elements", eve::test::scalar::all_types)
<typename T>(tts::type<T>) { random_masks<8, T, 16>(); };

TTS_CASE_TPL("compress_mask_num 32 elements", eve::test::scalar::all_types)
<typename T>(tts::type<T>) { random_masks<8, T, 32>(); };
