//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"
#include <eve/detail/meta.hpp>

TTS_CASE("eve::_::unroll")
{
  // A void lambda is called once per index, in index order, indices are 0..N-1
  {
    int i = 0;
    eve::_::unroll<4>([&](auto j)
    {
      TTS_EXPECT(i == static_cast<int>(j()));
      ++i;
    });

    TTS_EQUAL(i, 4);
  }

  {
    int i = 0;
    eve::_::unroll<17>([&](auto j)
    {
      TTS_EQUAL(i, static_cast<int>(j()));
      ++i;
    });

    TTS_EQUAL(i, 17);
  }

  // A bool lambda is folded with &&, which short-circuits on the first false
  {
    int i = 0;
    bool res = eve::_::unroll<4>([&](auto)
    {
      ++i;
      return true;
    });

    TTS_EXPECT(res);
    TTS_EQUAL(i, 4);
  }

  {
    int i = 0;
    bool res = eve::_::unroll<8>([&](auto j)
    {
      TTS_EQUAL(i, static_cast<int>(j()));
      ++i;
      return i < 3;
    });

    TTS_EXPECT_NOT(res);
    TTS_EQUAL(i, 3);
  }
};

TTS_CASE("eve::_::unroll continuation")
{
  // !unroll<N>(negated predicate) stops at the first call returning true,
  // i.e. the same control flow as the former for_until_
  {
    int i = 0;
    bool res = !eve::_::unroll<4>([&](auto j)
    {
      TTS_EQUAL(i, static_cast<int>(j()));
      ++i;
      return true;
    });

    TTS_EXPECT_NOT(res);
    TTS_EQUAL(i, 4);
  }

  {
    int i = 0;
    bool res = !eve::_::unroll<8>([&](auto j)
    {
      TTS_EQUAL(i, static_cast<int>(j()));
      ++i;
      return !(i == 4);
    });

    TTS_EXPECT(res);
    TTS_EQUAL(i, 4);
  }
};

TTS_CASE("eve::_::apply")
{
  // Indices are passed as std::integral_constant<std::size_t, i> values
  // usable both as constant expressions and through implicit conversion
  {
    std::size_t res = eve::_::apply<4>([](auto... j)
    {
      return (j() + ...);
    });

    TTS_EQUAL(res, static_cast<std::size_t>(0 + 1 + 2 + 3));
  }

  {
    // The pack can be deduced as a non-type pack
    std::size_t res = eve::_::apply<3>([]<std::size_t... I>(std::integral_constant<std::size_t, I>...)
    {
      return ((10 * I) + ...);
    });

    TTS_EQUAL(res, static_cast<std::size_t>(0 + 10 + 20));
  }
};
