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

#include <bit>

template<typename T>
void for_each_group_size(auto op)
{
  [&]<std::size_t... I>(std::index_sequence<I...>) { (op(eve::lanes<(1 << I)>), ...); }
  (std::make_index_sequence<std::bit_width(std::size_t(T::size()))> {});
}

template<std::ptrdiff_t G>
struct ManualCountTrueInGroups
{
  template<typename T, typename C>
  auto operator()(T v, C mask) const
  {
    auto count_group = [&](std::ptrdiff_t group)
    {
      std::ptrdiff_t expected = 0;

      for (std::ptrdiff_t i = 0; i < T::size(); ++i)
        if (i / G == group && v.get(i) && mask_at(mask, i))
          ++expected;

      return expected;
    };

    return [&]<std::size_t... I>(std::index_sequence<I...>)
    {
      return kumi::array<std::ptrdiff_t, sizeof...(I)>{count_group(I)...};
    }(std::make_index_sequence<T::size() / G>{});
  }
};

template<std::ptrdiff_t G, typename Callable = decltype(eve::count_true_in_groups)>
struct WithGroupSize
{
  Callable callable;

  auto operator()(auto v) const { return callable(v, eve::lanes<G>); }

  template<typename C>
  requires requires(Callable f, C c) { f[c]; }
  auto operator[](C c) const
  {
    auto masked = callable[c];
    return WithGroupSize<G, decltype(masked)>{masked};
  }
};

TTS_CASE_TPL("Check eve::count_true_in_groups return type", eve::test::simd::all_types)
<typename T>(tts::type<T>)
{
  using L = eve::logical<T>;

  for_each_group_size<T>([]<std::ptrdiff_t G>(eve::lanes_t<G> g)
  {
    using expected_t = kumi::array<std::ptrdiff_t, T::size() / G>;

    TTS_EXPR_IS((eve::count_true_in_groups(L(), g)), expected_t);
    TTS_EXPR_IS((eve::count_true_in_groups(eve::top_bits{L()}, g)), expected_t);
    TTS_EXPR_IS((eve::count_true_in_groups[eve::ignore_none](L(), g)), expected_t);
    TTS_EXPR_IS((eve::count_true_in_groups[L()](L(), g)), expected_t);
    TTS_EXPR_IS((eve::count_true_in_groups[true](L(), g)), expected_t);
  });
};

TTS_CASE_TPL("Check eve::count_true_in_groups rejects else_", eve::test::simd::all_types)
<typename T>(tts::type<T>)
{
  const eve::logical<T> m{};
  const auto logical_else  = eve::if_(m).else_(1);
  const auto relative_else = eve::ignore_first(1).else_(1);

  TTS_EXPECT_NOT_COMPILES(m, logical_else, { eve::count_true_in_groups[logical_else](m, eve::lanes<1>); });
  TTS_EXPECT_NOT_COMPILES(m, relative_else, { eve::count_true_in_groups[relative_else](m, eve::lanes<1>); });
};

TTS_CASE("Check eve::count_true_in_groups example")
{
  eve::wide<int, 8> x{1, 0, 1, 1, 0, 0, 0, 1};

  TTS_EQUAL(eve::count_true_in_groups(x == 1, eve::lanes<2>), (kumi::array<std::ptrdiff_t, 4>{1, 2, 0, 1}));
  TTS_EQUAL(eve::count_true_in_groups(x == 1, eve::lanes<4>), (kumi::array<std::ptrdiff_t, 2>{3, 1}));
  TTS_EQUAL(eve::count_true_in_groups[eve::ignore_first(1)](x == 1, eve::lanes<2>), (kumi::array<std::ptrdiff_t, 4>{0, 2, 0, 1}));
};

TTS_CASE_TPL("Check eve::count_true_in_groups behavior on wides and top_bits", eve::test::simd::all_types)
<typename T>(tts::type<T>)
{
  for_each_group_size<T>([]<std::ptrdiff_t G>(eve::lanes_t<G>)
  {
    logical_reduction_simd_test_cases<ManualCountTrueInGroups<G>>(WithGroupSize<G>{eve::count_true_in_groups}, eve::as<T>{});
  });
};
