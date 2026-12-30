//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#pragma once

#include "test.hpp"

#include <eve/module/core.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>

using namespace eve;

template<typename F, typename T, typename U>
void test_with_types(F f)
{
  TTS_TYPE_IS(decltype(f(T{}, U{})), (eve::as_wide_as_t<T, U>));
  TTS_TYPE_IS(decltype(f(kumi::make_tuple(T{}, U{}))), (eve::as_wide_as_t<T, U>));
  TTS_TYPE_IS(decltype(f(U{}, T{})), (eve::as_wide_as_t<U, T>));
  TTS_TYPE_IS(decltype(f(kumi::make_tuple(U{}, T{}))), (eve::as_wide_as_t<U, T>));

  TTS_TYPE_IS(decltype(f(T{}, U{}, T{})), (eve::as_wide_as_t<T, U>));
  TTS_TYPE_IS(decltype(f(kumi::make_tuple(T{}, U{}, T{}))), (eve::as_wide_as_t<T, U>));
}

template<typename T, typename F>
void bit_test_scalar_return_type(F f)
{
  TTS_EXPR_IS(f(T{}, T{}), T);

  // test signedness
  if constexpr (std::signed_integral<T>)
  {
    test_with_types<F, T, std::make_unsigned_t<T>>(f);
  }

  // test mixed integral & floating point
  else if constexpr (eve::floating_value<T>)
  {
    test_with_types<F, T, eve::as_integer_t<T>>(f);
  }
}

template<typename T, typename F>
void bit_test_simd_return_type(F f)
{
  using v_t = element_type_t<T>;

  TTS_EXPR_IS(f(T{}, T{}), T);

  test_with_types<F, T, v_t>(f);

  // test signedness
  if constexpr (std::signed_integral<T>)
  {
    using U = std::make_unsigned_t<T>;
    using e_u = element_type_t<U>;
    test_with_types<F, T, U>(f);
    test_with_types<F, T, e_u>(f);

    // signedness + size diff
    if constexpr (sizeof(e_u) >= 2)
    {
      using DT = eve::as_wide_as_t<eve::downgrade_t<e_u>, typename T::template rescale<eve::width_v<T> * 2>>;
      test_with_types<F, T, DT>(f);
    }
  }

  //test mixed integral & floating point
  else if constexpr (eve::floating_value<T>)
  {
    using U = eve::as_integer_t<T>;
    using e_u = element_type_t<U>;

    test_with_types<F, T, U>(f);
    test_with_types<F, T, e_u>(f);

    // mixed + size diff
    if constexpr (sizeof(e_u) >= 2)
    {
      using DT = eve::as_wide_as_t<eve::downgrade_t<e_u>, typename T::template rescale<eve::width_v<T> * 2>>;
      test_with_types<F, T, DT>(f);
    }
  }

  // test size
  using e_dt = eve::downgrade_t<v_t>;
  if constexpr (!std::same_as<e_dt, v_t>)
  {
    using DT = eve::as_wide_as_t<e_dt, typename T::template rescale<eve::width_v<T> * 2>>;
    test_with_types<F, T, DT>(f);
  }
}

template<typename T, typename F, typename TruthFn>
void bit_test_simd_inner(F fn, TruthFn truthFn, T a, T b, [[maybe_unused]] T c)
{
  const auto invoke_truth_fn = [&](auto va, auto vb, simd_value auto... vc)
  {
    using a_t = decltype(va);
    using b_t = decltype(vb);

    using ra_t = std::conditional_t<eve::simd_value<a_t>, a_t, eve::as_wide_as_t<a_t, b_t>>;
    using rb_t = std::conditional_t<eve::simd_value<b_t>, b_t, eve::as_wide_as_t<b_t, a_t>>;

    using u_t = eve::as_uinteger_t<ra_t>;

    const auto inA = eve::bit_cast(ra_t { va }, as<u_t>{});
    const auto inB = eve::bit_cast(rb_t { vb }, as<u_t>{});

    return eve::bit_cast(eve::_::map(truthFn, inA, inB, eve::bit_cast(vc, as<u_t>{})...), as<ra_t>{});
  };

  const auto run_case = [&](auto va, auto vb, auto vc)
  {
    // 2-arg version
    const auto res = invoke_truth_fn(va, vb);
    const auto resi = invoke_truth_fn(vb, va);

    TTS_BIT_EQUAL(fn(va, vb), res);
    TTS_BIT_EQUAL(fn(vb, va), resi);
    TTS_BIT_EQUAL(fn(kumi::make_tuple(va, vb)), res);

    // 3-arg version
    const auto res3 = invoke_truth_fn(va, vb, vc);
    const auto res3i = invoke_truth_fn(vb, va, vc);

    TTS_BIT_EQUAL(fn(va, vb, vc), res3);
    TTS_BIT_EQUAL(fn(vb, va, vc), res3i);
    TTS_BIT_EQUAL(fn(kumi::make_tuple(va, vb, vc)), res3);
  };

  run_case(a, b, c);
  run_case(a, b.get(0), c);

  // downgraded
  using v_t  = eve::element_type_t<T>;
  using d_t  = eve::downgrade_t<v_t>;
  if constexpr (!std::same_as<d_t, v_t>)
  {
    using DT = eve::as_wide_as_t<d_t, typename T::template rescale<eve::width_v<T> * 2>>;
    auto db  = tts::poison(eve::bit_cast(b, eve::as<DT>{}));
    run_case(a, db, c);
  }

  // mixed types
  if constexpr (eve::floating_value<T>)
  {
    using u_t = eve::as_uinteger_t<T>;
    auto ub  = tts::poison(eve::bit_cast(b, eve::as<u_t>{}));
    run_case(a, ub, c);
    run_case(a, ub.get(0), c);

    // mixed + downgraded
    if constexpr (sizeof(T) >= 2)
    {
      using du_t = eve::downgrade_t<u_t>;
      using cdu_t = eve::as_wide_as_t<eve::element_type_t<du_t>, typename T::template rescale<eve::width_v<T> * 2>>;
      auto dub  = tts::poison(eve::bit_cast(b, eve::as<cdu_t>{}));
      run_case(a, dub, c);
    }
  }
}

template<typename T>
constexpr bool bit_test_has_alternative() noexcept
{
  if constexpr (eve::conditional_expr<T>) return T::has_alternative;
  else                                    return false;
}

template<conditional_expr C, typename Tgt, typename Arg>
EVE_ABI Tgt bit_compatible_alternative(C const& c, Arg a0, as<Tgt>)
{
  auto cast = [](auto v) {
    using T = std::remove_cvref_t<decltype(v)>;

    if constexpr (scalar_value<T>)
    {
      using ut_t = as_uinteger_t<T>;
      using utgt_et = element_type_t<as_uinteger_t<Tgt>>;

      const auto uv = eve::bit_cast(v, as<ut_t>{});

      if constexpr (sizeof(T) > sizeof(utgt_et))
      {
        EVE_ASSERT((uv >> (sizeof(utgt_et) * 8)) == ut_t{ 0 },
          "[eve::bit_compatible_alternative] Alternative value has non-zero truncated bits");
        return eve::bit_cast(static_cast<utgt_et>(uv), as_element<Tgt>{});
      }
      else
      {
        return eve::bit_cast(static_cast<utgt_et>(uv), as_element<Tgt>{});
      }
    }
    else
    {
      return eve::bit_cast(v, as<Tgt>{});
    }
  };

  if constexpr( C::has_alternative )          return Tgt{ cast(c.alternative) };
  else
  {
    if      constexpr(logical_value<Tgt>)                                     return false_(as<Tgt>());
    else if constexpr(std::same_as<element_type_t<Arg>, element_type_t<Tgt>>) return Tgt { a0 };
    else                                                                      return Tgt{ cast(a0) };
  }
}

template<typename T, typename Mask, typename F>
void bit_test_simd_inner_cx(F fn, T a, T b, T c, Mask mask)
{
  const auto run_case = [&](auto va, auto vb, auto vc)
  {
    const auto res = fn(va, vb);
    const auto resi = fn(vb, va);

    const auto res3 = fn(va, vb, vc);
    const auto res3i = fn(vb, va, vc);

    if constexpr (eve::conditional_expr<Mask>)
    {
      const auto alt = bit_compatible_alternative(mask, va, as(res));
      const auto alti = bit_compatible_alternative(mask, vb, as(resi));

      TTS_BIT_EQUAL(fn[mask](va, vb), eve::if_else(mask, res, alt));
      TTS_BIT_EQUAL(fn[mask](vb, va), eve::if_else(mask, resi, alti));
      TTS_BIT_EQUAL(fn[mask](kumi::make_tuple(va, vb)), eve::if_else(mask, res, alt));

      TTS_BIT_EQUAL(fn[mask](va, vb, vc), eve::if_else(mask, res3, alt));
      TTS_BIT_EQUAL(fn[mask](vb, va, vc), eve::if_else(mask, res3i, alti));
      TTS_BIT_EQUAL(fn[mask](kumi::make_tuple(va, vb, vc)), eve::if_else(mask, res3, alt));
    }
    else
    {
      TTS_BIT_EQUAL(fn[mask](va, vb), eve::if_else(mask, res, va));
      TTS_BIT_EQUAL(fn[mask](vb, va), eve::if_else(mask, resi, vb));
      TTS_BIT_EQUAL(fn[mask](kumi::make_tuple(va, vb)), eve::if_else(mask, res, va));

      TTS_BIT_EQUAL(fn[mask](va, vb, vc), eve::if_else(mask, res3, va));
      TTS_BIT_EQUAL(fn[mask](vb, va, vc), eve::if_else(mask, res3i, vb));
      TTS_BIT_EQUAL(fn[mask](kumi::make_tuple(va, vb, vc)), eve::if_else(mask, res3, va));
    }
  };

  run_case(a, b, c);
  run_case(a, b.get(0), c);

  // mixed types
  if constexpr (eve::floating_value<T> && !bit_test_has_alternative<Mask>())
  {
    using u_t = eve::as_uinteger_t<T>;
    auto ub  = tts::poison(eve::bit_cast(b, eve::as<u_t>{}));
    run_case(a, ub, c);
    run_case(a, ub.get(0), c);
  }
}

template<typename T, typename F, typename TruthFn>
void bit_test_simd(F fn, TruthFn truthFn, T a, T b, T c)
{
  bit_test_simd_inner(fn, truthFn, a, b, c);

  bit_test_simd_inner_cx(fn, a, b, c, eve::ignore_none);
  bit_test_simd_inner_cx(fn, a, b, c, eve::ignore_all);
  bit_test_simd_inner_cx(fn, a, b, c, true);
  bit_test_simd_inner_cx(fn, a, b, c, false);

  eve::logical<T> m = tts::poison(eve::logical<T>{ [](auto i, auto) { return i % 2 == 0; } });
  bit_test_simd_inner_cx(fn, a, b, c, m);
  bit_test_simd_inner_cx(fn, a, b, c, if_(m).else_(24));
  bit_test_simd_inner_cx(fn, a, b, c, if_(m).else_(T{ 30 }));

  constexpr auto width = eve::width_v<T>;

  eve::logical<eve::wide<double, width>> md { [](auto i, auto) { return i % 2 == 0; } };
  bit_test_simd_inner_cx(fn, a, b, c, if_(md).else_(24));

  eve::logical<eve::wide<std::int8_t, width>> mi { [](auto i, auto) { return i % 2 == 0; } };
  bit_test_simd_inner_cx(fn, a, b, c, if_(mi).else_(24));

  if constexpr (width >= 2)
  {
    bit_test_simd_inner_cx(fn, a, b, c, eve::ignore_extrema(1, 1));
    bit_test_simd_inner_cx(fn, a, b, c, eve::ignore_extrema(width / 2, width / 2));
    bit_test_simd_inner_cx(fn, a, b, c, eve::ignore_extrema(width / 4, width / 4));
  }
}

#ifdef SPY_SIMD_IS_RISCV_FIXED_RVV
template<typename T>
using rvv_scalar_filter = eve::test::wides<tts::types<T>>::template rvv_pred<eve::as_wide_t<T>>;
using bit_test_scalar_types = tts::filter<rvv_scalar_filter, eve::test::scalar::all_types_wf16>::types_list;
#else
using bit_test_scalar_types = eve::test::scalar::all_types_wf16;
#endif

template<typename T, std::size_t N, typename F, typename TruthFn>
void bit_test_scalars(F fn, TruthFn truthFn)
{
  using u_t = eve::as_uinteger_t<T>;

  [&]<std::size_t... I>(std::index_sequence<I...>)
  {
    const auto bits = [](std::size_t i)
    {
      return static_cast<u_t>((u_t{1} << (sizeof(u_t) * 8 - 1)) | (i + 1));
    };

    const auto expected = eve::bit_cast(truthFn(bits(I)...), eve::as<T>{});

    TTS_BIT_EQUAL(fn(eve::bit_cast(bits(I), eve::as<T>{})...), expected);
    TTS_BIT_EQUAL(fn(kumi::make_tuple(eve::bit_cast(bits(I), eve::as<T>{})...)), expected);
  }(std::make_index_sequence<N>{});
}

template<typename T, typename F, typename TruthFn>
void bit_test_scalar_register(F fn, TruthFn truthFn)
{
  constexpr std::size_t width = eve::expected_width_v<T>;

  if constexpr(width > 2) bit_test_scalars<T, width - 1>(fn, truthFn);
  bit_test_scalars<T, width>(fn, truthFn);
  bit_test_scalars<T, width + 1>(fn, truthFn);
  bit_test_scalars<T, 2 * width>(fn, truthFn);
}
