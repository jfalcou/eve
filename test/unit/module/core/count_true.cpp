//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================

#include "test.hpp"
#include "unit/module/core/reduction_test.hpp"

#include <eve/module/core.hpp>

TTS_CASE_TPL("Check eve::count_true return type (wide)", eve::test::simd::all_types)
<typename T>(tts::type<T>)
{
  const T val{};

  TTS_EXPR_IS((eve::count_true(eve::logical<T>())), std::ptrdiff_t);
  TTS_EXPR_IS((eve::count_true[eve::ignore_none](eve::logical<T>())), std::ptrdiff_t);
  TTS_EXPR_IS((eve::count_true[val > 0](eve::logical<T>())), std::ptrdiff_t);
  TTS_EXPR_IS((eve::count_true[true](eve::logical<T>())), std::ptrdiff_t);
};

TTS_CASE_TPL("Check eve::count_true return type (scalar)", eve::test::scalar::all_types)
<typename T>(tts::type<T>)
{
  TTS_EXPR_IS((eve::count_true(eve::logical<T>())), std::ptrdiff_t);
  TTS_EXPR_IS((eve::count_true[eve::ignore_none](eve::logical<T>())), std::ptrdiff_t);
  TTS_EXPR_IS((eve::count_true[true](eve::logical<T>())), std::ptrdiff_t);
};

TTS_CASE("Check eve::count_true return type (edge cases)")
{
  TTS_EXPR_IS((eve::count_true(bool{})), std::ptrdiff_t);
  TTS_EXPR_IS((eve::count_true[eve::ignore_none](bool{})), std::ptrdiff_t);
  TTS_EXPR_IS((eve::count_true[true](bool{})), std::ptrdiff_t);
};

TTS_CASE_TPL("Check eve::count_true rejects else_", eve::test::simd::all_types)
<typename T>(tts::type<T>)
{
  const eve::logical<T> m{};
  const auto logical_else  = eve::if_(m).else_(1);
  const auto relative_else = eve::ignore_first(1).else_(1);

  TTS_EXPECT_NOT_COMPILES(m, logical_else, { eve::count_true[logical_else](m); });
  TTS_EXPECT_NOT_COMPILES(m, relative_else, { eve::count_true[relative_else](m); });
};

struct ManualCountTrue
{
  template<typename T, typename C>
  std::ptrdiff_t operator()(T v, C mask) const
  {
    if constexpr (eve::scalar_value<T> || std::same_as<T, bool>)
    {
      return std::ptrdiff_t{v && mask};
    }
    else
    {
      std::ptrdiff_t expected = 0;

      for (int i = 0; i < v.size(); ++i)
          if (v.get(i) && mask_at(mask, i))
            ++expected;

      return expected;
    }
  }
};

TTS_CASE("Check eve::count_true booleans")
{
  logical_reduction_test_case<ManualCountTrue>(eve::count_true, true);
  logical_reduction_test_case<ManualCountTrue>(eve::count_true, false);
};

TTS_CASE_TPL("Check eve::count_true behavior on scalars", eve::test::scalar::all_types)
<typename T>(tts::type<T>)
{
  logical_reduction_test_case<ManualCountTrue>(eve::count_true, eve::logical<T>{true});
  logical_reduction_test_case<ManualCountTrue>(eve::count_true, eve::logical<T>{false});
};

TTS_CASE_TPL("Check eve::count_true behavior on wides and top_bits", eve::test::simd::all_types)
<typename T>(tts::type<T>)
{
  logical_reduction_simd_test_cases<ManualCountTrue>(eve::count_true, eve::as<T>{});
};
