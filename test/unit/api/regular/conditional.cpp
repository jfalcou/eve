//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#include <eve/module/core.hpp>
#include "test.hpp"
#include <cstddef>

#include <eve/wide.hpp>

#if defined(SPY_SIMD_IS_X86_AVX512)
template<typename Type, typename Cond> void check_conditional_bits()
{
  if constexpr( !eve::aggregated_abi<Type> )
  {
    using m_t = typename eve::logical<Type>::storage_type::type;
    m_t bits_mask = m_t(~eve::_::set_lower_n_bits<m_t>(Type::size()));

    for(std::ptrdiff_t i = 0;i <= Type::size();i++)
    {
      auto ignore_mask = Cond(i).mask(eve::as<Type>()).storage().value;
      TTS_EQUAL( m_t(ignore_mask & bits_mask), m_t(0) );
    }
  }
}
#endif

TTS_CASE_TPL( "ignore_all behavior", eve::test::simd::all_types)
<typename type>(tts::type<type>)
{
  using eve::logical;
  using eve::relative_conditional_expr;
  using eve::ignore_all;
  using eve::if_else;
  using eve::as;

  TTS_EXPECT( relative_conditional_expr<eve::ignore_all_>  );

  TTS_EXPR_IS(ignore_all.mask( as<type>() ), logical<type> );

  TTS_EQUAL( ignore_all.mask( as<type>() )           , eve::false_( as<type>()) );
  TTS_EQUAL( (if_else(ignore_all,type(42), type(69))) , type(69)                );

#if defined(SPY_SIMD_IS_X86_AVX512)
  if constexpr( !eve::aggregated_abi<type> )
    TTS_EQUAL( ignore_all.mask(as<type>()).storage().value, 0U );
#endif

  // For half_c wide, checks we don't have spurious true in the outside values
  using abi = typename type::abi_type;
  if constexpr( abi::is_wide_logical && !eve::use_complete_storage<type> )
  {
    using e_t   = eve::element_type_t<type>;
    using abi_t = typename type::abi_type;
    using w_t   = eve::wide<e_t, eve::max_native_width_v<e_t, abi_t> >;

    eve::logical<w_t> values = eve::bit_cast( ignore_all.mask(as<type>())
                                            , eve::as<eve::logical<w_t>>()
                                            );

    TTS_EQUAL(values, eve::false_(as(values)));
  }
};

TTS_CASE_TPL( "ignore_none behavior", eve::test::simd::all_types)
<typename type>(tts::type<type>)
{
  using eve::logical;
  using eve::relative_conditional_expr;
  using eve::ignore_none;
  using eve::if_else;
  using eve::as;

  TTS_EXPECT( relative_conditional_expr<eve::ignore_none_>  );

  TTS_EXPR_IS(ignore_none.mask( as<type>() ), logical<type> );

  TTS_EQUAL( ignore_none.mask( as<type>() )            , eve::true_( as<type>() )  );
  TTS_EQUAL( (if_else(ignore_none,type(42), type(69)))  , type(42)                  );

#if defined(SPY_SIMD_IS_X86_AVX512)
  if constexpr( !eve::aggregated_abi<type> )
  {
    using m_t = typename eve::logical<type>::storage_type::type;
    TTS_EQUAL ( ignore_none.mask(as<type>()).storage().value
              , eve::_::set_lower_n_bits<m_t>(type::size())
              );
  }
#endif

  // For half_c wide, checks we don't have spurious true in the outside values
  using e_t  = eve::element_type_t<type>;
  if constexpr(    !eve::emulated_abi<type> && type::abi_type::has_defined_logical_tail
                && (eve::width_v<type> < eve::fundamental_width_v<e_t>) )
  {
    using abi_t = typename type::abi_type;
    using w_t   = eve::wide<e_t, eve::max_native_width_v<e_t, abi_t> >;

    eve::logical<w_t> values = eve::bit_cast( ignore_none.mask(as<type>())
                                            , eve::as<eve::logical<w_t>>()
                                            );

    eve::logical<w_t> mask_ref = [=](auto i, auto) { return i<type::size(); };

    TTS_EQUAL(values, mask_ref);
  }
};

TTS_CASE_TPL( "keep_first behavior", eve::test::simd::all_types)
<typename type>(tts::type<type>)
{
  using eve::logical;
  using eve::relative_conditional_expr;
  using eve::keep_first;
  using eve::if_else;
  using eve::as;

  TTS_EXPECT( relative_conditional_expr<eve::keep_first>  );

  type value = [](auto i, auto) { return 1+i; };

  TTS_EXPR_IS(keep_first(0).mask( as<type>() ), logical<type> );

  TTS_EQUAL( keep_first(type::size()).mask(as<type>()).bits(), eve::true_(as<type>()).bits());
  TTS_EQUAL( (if_else(keep_first(type::size()),value, type(69))), value                   );

  for(std::ptrdiff_t i = 1;i < type::size();i++)
  {
    logical<type> mref  = [i](auto j, auto) { return j < i; };
    type          ref   = [i,&value](auto j, auto) { return (j < i) ? value.get(j) : 69.f; };

    TTS_EQUAL( keep_first(i).mask(as<type>()).bits(), mref.bits() );
    TTS_EQUAL( (if_else(keep_first(i),value, type(69))), ref);
  }

  TTS_EQUAL( keep_first(0).mask(as<type>()).bits(), eve::false_(as<type>()).bits());
  TTS_EQUAL( (if_else(keep_first(0),value, type(69))) , type(69)                  );

#if defined(SPY_SIMD_IS_X86_AVX512)
  check_conditional_bits<type, keep_first>();
#endif

  // For half_c wide, checks we don't have spurious true in the outside values
  using e_t  = eve::element_type_t<type>;
  if constexpr(    !eve::emulated_abi<type> && type::abi_type::has_defined_logical_tail
                && (eve::width_v<type> < eve::fundamental_width_v<e_t>) )
  {
    for(std::ptrdiff_t i = 0;i <= type::size();i++)
    {
      using abi_t = typename type::abi_type;
      using w_t   = eve::wide<e_t, eve::max_native_width_v<e_t, abi_t> >;

      eve::logical<w_t> values = eve::bit_cast( keep_first(i).mask(as<type>())
                                                , eve::as<eve::logical<w_t>>()
                                                );
      eve::logical<w_t> mask_ref = [=](auto n, auto) { return n<i; };

      TTS_EQUAL(values, mask_ref);
    }
  }
};

TTS_CASE_TPL( "ignore_last behavior", eve::test::simd::all_types)
<typename type>(tts::type<type>)
{
  using eve::logical;
  using eve::relative_conditional_expr;
  using eve::ignore_last;
  using eve::if_else;
  using eve::as;

  TTS_EXPECT( relative_conditional_expr<eve::ignore_last>  );

  type value = [](auto i, auto) { return 1+i; };

  TTS_EXPR_IS(ignore_last(0).mask( as<type>() ), logical<type> );

  TTS_EQUAL( ignore_last(0).mask(as<type>()).bits(), eve::true_(as<type>()).bits());
  TTS_EQUAL( (if_else(ignore_last(0),value, type(69))), value                   );

  for(std::ptrdiff_t i = 1;i < type::size();i++)
  {
    logical<type> mref  = [i](auto j, auto c) { return j < c-i; };
    type          ref   = [i,&value](auto j, auto c) { return (j < c-i) ? value.get(j) : 69; };

    TTS_EQUAL( ignore_last(i).mask(as<type>()).bits(), mref.bits() );
    TTS_EQUAL( (if_else(ignore_last(i),value, type(69))), ref);
  }

  TTS_EQUAL( ignore_last(type::size()).mask(as<type>())          , eve::false_( as<type>() ) );
  TTS_EQUAL( (if_else(ignore_last(type::size()),value, type(69))) , type(69)                  );

#if defined(SPY_SIMD_IS_X86_AVX512)
  check_conditional_bits<type, ignore_last>();
#endif

  // For half_c wide, checks we don't have spurious true in the outside values
  using e_t  = eve::element_type_t<type>;
  if constexpr(    !eve::emulated_abi<type> && type::abi_type::has_defined_logical_tail
                && (eve::width_v<type> < eve::fundamental_width_v<e_t>) )
  {
    for(std::ptrdiff_t i = 0;i <= type::size();i++)
    {
      using abi_t = typename type::abi_type;
      using w_t   = eve::wide<e_t, eve::max_native_width_v<e_t, abi_t> >;

      eve::logical<w_t> values = eve::bit_cast( ignore_last(i).mask(as<type>())
                                              , eve::as<eve::logical<w_t>>()
                                              );
      eve::logical<w_t> mask_ref = [=](auto n, auto) { return n<(type::size()-i); };

      TTS_EQUAL(values, mask_ref);
    }
  }
};

TTS_CASE_TPL( "keep_last behavior", eve::test::simd::all_types)
<typename type>(tts::type<type>)
{
  using eve::logical;
  using eve::relative_conditional_expr;
  using eve::keep_last;
  using eve::if_else;
  using eve::as;

  TTS_EXPECT( relative_conditional_expr<eve::keep_last>  );

  type value = [](auto i, auto) { return 1+i; };

  TTS_EXPR_IS(keep_last(0).mask( as<type>() ), logical<type> );

  TTS_EQUAL( keep_last(type::size()).mask(as<type>()).bits(), eve::true_(as<type>()).bits());
  TTS_EQUAL( (if_else(keep_last(type::size()),value, type(69))), value                   );

  for(std::ptrdiff_t i = 1;i < type::size();i++)
  {
    logical<type> mref  = [i](auto j, auto c) { return j >= c-i; };
    type          ref   = [i,&value](auto j, auto c) { return (j >= c-i) ? value.get(j) : 69.f; };

    TTS_EQUAL( keep_last(i).mask(as<type>()).bits(), mref.bits() );
    TTS_EQUAL( (if_else(keep_last(i),value, type(69))), ref);
  }

  TTS_EQUAL( keep_last(0).mask(as<type>()).bits(), eve::false_(as<type>()).bits() );
  TTS_EQUAL( (if_else(keep_last(0),value, type(69))) , type(69)                     );

#if defined(SPY_SIMD_IS_X86_AVX512)
  check_conditional_bits<type, keep_last>();
#endif

  // For half_c wide, checks we don't have spurious true in the outside values
  using e_t  = eve::element_type_t<type>;
  if constexpr(    !eve::emulated_abi<type> && type::abi_type::has_defined_logical_tail
                && (eve::width_v<type> < eve::fundamental_width_v<e_t>) )
  {
    for(std::ptrdiff_t i = 0;i <= type::size();i++)
    {
      using abi_t = typename type::abi_type;
      using w_t   = eve::wide<e_t, eve::max_native_width_v<e_t, abi_t> >;

      eve::logical<w_t> values = eve::bit_cast( keep_last(i).mask(as<type>())
                                              , eve::as<eve::logical<w_t>>()
                                              );
      eve::logical<w_t> mask_ref = [=](auto n, auto)  { return    n>=(type::size()-i)
                                                              &&  n < type::size();
                                                      };

      TTS_EQUAL(values, mask_ref);
    }
  }
};

TTS_CASE_TPL( "ignore_first behavior", eve::test::simd::all_types)
<typename type>(tts::type<type>)
{
  using eve::logical;
  using eve::relative_conditional_expr;
  using eve::ignore_first;
  using eve::if_else;
  using eve::as;

  TTS_EXPECT( relative_conditional_expr<eve::ignore_first>  );

  type value = [](auto i, auto) { return 1+i; };

  TTS_EXPR_IS(ignore_first(0).mask( as<type>() ), logical<type> );

  TTS_EQUAL( ignore_first(0).mask(as<type>()).bits(), eve::true_(as<type>()).bits());
  TTS_EQUAL( (if_else(ignore_first(0),value, type(69))), value  );

  for(std::ptrdiff_t i = 1;i < type::size();i++)
  {
    logical<type> mref  = [i](auto j, auto) { return j >= i; };
    type          ref   = [i,&value](auto j, auto) { return (j >= i) ? value.get(j) : 69.f; };

    TTS_EQUAL( ignore_first(i).mask(as<type>()).bits(), mref.bits() );
    TTS_EQUAL( (if_else(ignore_first(i),value, type(69))), ref);
  }

  TTS_EQUAL( ignore_first(type::size()).mask(as<type>()).bits(), eve::false_(as<type>()).bits());
  TTS_EQUAL( (if_else(ignore_first(type::size()),value, type(69))) , type(69)                );

#if defined(SPY_SIMD_IS_X86_AVX512)
  check_conditional_bits<type,ignore_first>();
#endif

  // For half_c wide, checks we don't have spurious true in the outside values
  using e_t  = eve::element_type_t<type>;
  if constexpr(    !eve::emulated_abi<type> && type::abi_type::has_defined_logical_tail
                && (eve::width_v<type> < eve::fundamental_width_v<e_t>) )
  {
    for(std::ptrdiff_t i = 0;i <= type::size();i++)
    {
      using abi_t = typename type::abi_type;
      using w_t   = eve::wide<e_t, eve::max_native_width_v<e_t, abi_t> >;

      eve::logical<w_t> values = eve::bit_cast( ignore_first(i).mask(as<type>())
                                              , eve::as<eve::logical<w_t>>()
                                              );
      eve::logical<w_t> mask_ref = [=](auto n, auto)  { return    n>= i
                                                              &&  n < type::size();
                                                      };

      TTS_EQUAL(values, mask_ref);
    }
  }
};

TTS_CASE_TPL( "keep_between behavior", eve::test::simd::all_types)
<typename type>(tts::type<type>)
{
  using eve::logical;
  using eve::relative_conditional_expr;
  using eve::keep_between;
  using eve::if_else;
  using eve::as;

  TTS_EXPECT( relative_conditional_expr<eve::keep_between>  );

  type value = [](auto i, auto) { return 1+i; };

  TTS_EXPR_IS(keep_between(0,1).mask( as<type>() ), logical<type> );

  for(int fi = 0;fi < type::size();fi++)
  {
    for(int li = fi;li <= type::size();li++)
    {
        logical<type> mref  = [&](auto j, auto) { return (j >= fi && j < li); };
        type          ref   = [&](auto j, auto) { return (j >= fi && j < li) ? static_cast<eve::element_type_t<type>>(1+j) : static_cast<eve::element_type_t<type>>(69); };

        TTS_EQUAL( keep_between(fi,li).mask(as<type>()).bits(), mref.bits() ) << keep_between(fi,li);
        TTS_EQUAL( (if_else(keep_between(fi,li),value, type(69))), ref) << keep_between(fi,li);

#if defined(SPY_SIMD_IS_X86_AVX512)
  if constexpr( !eve::aggregated_abi<type> )
  {
    using m_t = typename eve::logical<type>::storage_type::type;
    m_t bits_mask = m_t(~eve::_::set_lower_n_bits<m_t>(type::size()));

    auto ignore_mask = keep_between(fi,li).mask(eve::as<type>()).storage().value;
    TTS_EQUAL( m_t(ignore_mask & bits_mask), m_t(0) );
  }
#endif
    }
  }

  // For half_c wide, checks we don't have spurious true in the outside values
  using e_t  = eve::element_type_t<type>;
  if constexpr(    !eve::emulated_abi<type> && type::abi_type::has_defined_logical_tail
                && (eve::width_v<type> < eve::fundamental_width_v<e_t>) )
  {
    for(std::ptrdiff_t i = 0;i <= type::size();i++)
    {
      for(std::ptrdiff_t j = 0;j <= type::size();j++)
      {
        using abi_t = typename type::abi_type;
        using w_t   = eve::wide<e_t, eve::max_native_width_v<e_t, abi_t> >;

        if(i<=j)
        {
          eve::logical<w_t> values = eve::bit_cast( keep_between(i,j).mask(as<type>())
                                                  , eve::as<eve::logical<w_t>>()
                                                  );
          eve::logical<w_t> mask_ref = [=](auto n, auto) { return n >= i && n < j; };

          TTS_EQUAL(values, mask_ref) << keep_between(i,j);
        }
      }
    }
  }
};

TTS_CASE_TPL( "ignore_first+last/ignore_extrema behavior", eve::test::simd::all_types)
<typename type>(tts::type<type>)
{
  using eve::logical;
  using eve::relative_conditional_expr;
  using eve::ignore_first;
  using eve::ignore_last;
  using eve::ignore_extrema;
  using eve::if_else;
  using eve::as;

  TTS_EXPECT( relative_conditional_expr<ignore_extrema>  );

  type value = [](auto i, auto) { return 1+i; };

  TTS_EXPR_IS( ((ignore_first(1) && ignore_last(0)).mask( as<type>() )), logical<type> );

  // All masks combo
  for(std::ptrdiff_t li = 0;li <=type::size();li++)
  {
    for(std::ptrdiff_t fi =0;fi <=type::size();fi++)
    {
      auto mref  = ignore_first(fi).mask(as<type>()) && ignore_last(li).mask(as<type>());
      type ref   = if_else(mref, value,  type(69));

      if(fi+li <= type::size())
      {
        TTS_EQUAL( (ignore_first(fi) && ignore_last(li)).mask(as<type>()).bits(), mref.bits() );
        TTS_EQUAL( (ignore_extrema(fi, li)).mask(as<type>()).bits(), mref.bits() );
        TTS_EQUAL( (if_else(ignore_first(fi) && ignore_last(li),value, type(69))), ref);
        TTS_EQUAL( (if_else(ignore_extrema(fi, li), value, type(69))), ref);

#if defined(SPY_SIMD_IS_X86_AVX512)
  if constexpr( !eve::aggregated_abi<type> )
  {
    using m_t = typename eve::logical<type>::storage_type::type;
    m_t bits_mask = m_t(~eve::_::set_lower_n_bits<m_t>(type::size()));

    auto ignore_mask = (ignore_first(fi) && ignore_last(li)).mask(eve::as<type>()).storage().value;
    TTS_EQUAL( m_t(ignore_mask & bits_mask), m_t(0) );

    auto ignore_mask_combined = (ignore_extrema(fi, li)).mask(eve::as<type>()).storage().value;
    TTS_EQUAL( m_t(ignore_mask_combined & bits_mask), m_t(0) );
  }
#endif
      }
    }
  }

  // For half_c wide, checks we don't have spurious true in the outside values
  using e_t  = eve::element_type_t<type>;
  if constexpr(    !eve::emulated_abi<type> && type::abi_type::has_defined_logical_tail
                && (eve::width_v<type> < eve::fundamental_width_v<e_t>) )
  {
    for(std::ptrdiff_t i = 0;i <= type::size();i++)
    {
      for(std::ptrdiff_t j = 0;j <= type::size();j++)
      {
        using abi_t = typename type::abi_type;
        using w_t   = eve::wide<e_t, eve::max_native_width_v<e_t, abi_t> >;

        if(i+j <= type::size())
        {
          eve::logical<w_t> values = eve::bit_cast( (ignore_first(i) && ignore_last(j)).mask(as<type>())
                                                  , eve::as<eve::logical<w_t>>()
                                                  );

          eve::logical<w_t> values_combined = eve::bit_cast(ignore_extrema(i, j).mask(as<type>()), eve::as<eve::logical<w_t>>());

          eve::logical<w_t> mask_ref = [=](auto n, auto) { return n >= i && n < (type::size()-j); };

          TTS_EQUAL(values, mask_ref);
          TTS_EQUAL(values_combined, mask_ref);
        }
      }
    }
  }
};

TTS_CASE("conditional/reverse")
{
  using T = eve::wide<int, 4>;

  auto rev = [](auto c) {
    return eve::reverse_conditional(c, eve::as<T>{});
  };

  TTS_CONSTEXPR_EQUAL(rev(eve::keep_first(3)),       eve::keep_last(3));
  TTS_CONSTEXPR_EQUAL(rev(eve::keep_last(3)),        eve::keep_first(3));
  TTS_CONSTEXPR_EQUAL(rev(eve::keep_between(0, 1)),  eve::keep_between(3, 4));

  TTS_CONSTEXPR_EQUAL(rev(eve::ignore_first(3)),      eve::ignore_last(3));
  TTS_CONSTEXPR_EQUAL(rev(eve::ignore_last(3)),       eve::ignore_first(3));
  TTS_CONSTEXPR_EQUAL(rev(eve::ignore_extrema(1, 2)), eve::ignore_extrema(2, 1));

  TTS_CONSTEXPR_EQUAL(rev(eve::keep_first(1).else_(0)), eve::keep_last(1).else_(0));
};

TTS_CASE("conditional/drop_alternative")
{
  TTS_CONSTEXPR_EQUAL(eve::drop_alternative(eve::keep_first(3)), eve::keep_first(3));
  TTS_CONSTEXPR_EQUAL(eve::drop_alternative(eve::keep_first(3).else_(1)), eve::keep_first(3));
};

TTS_CASE("conditional/else-generator")
{
  using type = eve::wide<int, 4>;

  eve::logical<type> mask = [](auto i, auto) { return i % 2 == 0; };
  type lhs = [](auto i, auto) { return 1 + i; };
  type rhs = [](auto i, auto) { return 10 + i; };
  type ref = [&](auto i, auto) { return mask.get(i) ? lhs.get(i) + rhs.get(i) : 0; };

  TTS_EQUAL(eve::add[eve::if_(mask).else_(eve::zero)](lhs, rhs), ref);
};

TTS_CASE("conditional/never_empty")
{
  using T   = eve::wide<int, 4>;
  auto  tgt = eve::as<T> {};

  auto check = [&](auto c)
  {
    eve::never_empty n {c};

    TTS_EQUAL(n.count(tgt), c.count(tgt));
    TTS_EQUAL(n.offset(tgt), c.offset(tgt));
    TTS_EQUAL(n.roffset(tgt), c.roffset(tgt));
    TTS_EQUAL(n.mask(tgt), c.mask(tgt));
    TTS_EQUAL(eve::top_bits<eve::logical<T>> {n}, eve::top_bits<eve::logical<T>> {c});

    TTS_TYPE_IS(decltype(eve::drop_never_empty(n)), decltype(c));
    TTS_EQUAL(eve::drop_never_empty(n), c);
    TTS_TYPE_IS(decltype(eve::drop_never_empty(c)), decltype(c));

    auto r = eve::reverse_conditional(n, tgt);
    TTS_TYPE_IS(decltype(r), eve::never_empty<decltype(eve::reverse_conditional(c, tgt))>);
    TTS_EQUAL(eve::drop_never_empty(r), eve::reverse_conditional(c, tgt));

    auto a  = c.else_(T {7});
    TTS_TYPE_IS(decltype(n.else_(T {7})), eve::never_empty<decltype(a)>);
    TTS_EQUAL(eve::drop_never_empty(n.else_(T {7})).mask(tgt), a.mask(tgt));

    eve::never_empty na {a};

    auto ba = eve::bit_cast_alternative(na, eve::as<unsigned> {});
    TTS_TYPE_IS(decltype(ba), eve::never_empty<decltype(eve::bit_cast_alternative(a, eve::as<unsigned> {}))>);

    if constexpr( decltype(a)::has_alternative )
    {
      auto twice = [](auto v) { return v + v; };
      TTS_TYPE_IS(decltype(eve::map_alternative(na, twice)), eve::never_empty<decltype(eve::map_alternative(a, twice))>);
      TTS_EQUAL(eve::map_alternative(na, twice).alternative, T {14});

      TTS_TYPE_IS(decltype(eve::drop_alternative(na)), decltype(n));
      TTS_TYPE_IS(decltype(na.rebase(1.5)), eve::never_empty<decltype(a.rebase(1.5))>);
    }

    TTS_TYPE_IS(std::remove_cvref_t<decltype(eve::load[n].options()[eve::condition_key])>, decltype(n));
    TTS_TYPE_IS(std::remove_cvref_t<decltype(eve::first_true[n].options()[eve::condition_key])>, decltype(c));
    TTS_TYPE_IS(std::remove_cvref_t<decltype(eve::iterate_selected[n].options()[eve::condition_key])>, decltype(c));
  };

  check(eve::ignore_none);
  check(eve::keep_first(3));
  check(eve::keep_last(1));
  check(eve::keep_between(1, 3));
  check(eve::ignore_first(3));
  check(eve::ignore_last(0));
  check(eve::ignore_extrema(1, 2));
};
