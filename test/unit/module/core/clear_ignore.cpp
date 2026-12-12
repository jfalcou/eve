//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#include <eve/module/core.hpp>
#include "test.hpp"

TTS_CASE_WITH( "Check behavior of clear_ignore(ignore_all/ignore_none)"
             , eve::test::simd::all_types
             , tts::logicals(0, 3)
             )
<typename T>(T data)
{
  TTS_EQUAL( eve::clear_ignore(data, eve::ignore_all ), eve::false_(eve::as(data)) );
  TTS_EQUAL( eve::clear_ignore(data, eve::ignore_none), data                         );
};

TTS_CASE_WITH( "Check behavior of clear_ignore(relative conditionals)"
             , eve::test::simd::all_types
             , tts::logicals(0, 3)
             )
<typename T>(T data)
{
  auto cleared = [&](auto ignore, auto keep)
  {
    T reference = data;
    for( std::ptrdiff_t i = 0; i < T::size(); ++i )
      if( !keep(i) ) reference.set(i, false);

    TTS_EQUAL( eve::clear_ignore(data, ignore), reference );
    // clear_ignore is replace_ignored with a false replacement for logicals.
    TTS_EQUAL( eve::clear_ignore(data, ignore)
             , eve::replace_ignored(data, ignore, eve::false_(eve::as(data))) );
  };

  for( std::ptrdiff_t k = 0; k <= T::size(); ++k )
  {
    cleared(eve::ignore_first(k), [=](auto i) { return i >= k; });
    cleared(eve::ignore_last(k),  [=](auto i) { return i < T::size() - k; });
    cleared(eve::keep_first(k),   [=](auto i) { return i < k; });
    cleared(eve::keep_last(k),    [=](auto i) { return i >= T::size() - k; });
  }

  for( std::ptrdiff_t f = 0; f < T::size(); ++f )
  {
    for( std::ptrdiff_t l = f; l <= T::size(); ++l )
    {
      cleared(eve::keep_between(f, l), [=](auto i) { return i >= f && i < l; });
      if( f + (T::size() - l) <= T::size() )
        cleared(eve::ignore_extrema(f, T::size() - l), [=](auto i) { return i >= f && i < l; });
    }
  }
};

TTS_CASE_WITH( "Check behavior of clear_ignore(if_)"
             , eve::test::simd::all_types
             , tts::logicals(0, 3), tts::logicals(1, 2)
             )
<typename T>(T data, T mask)
{
  TTS_EQUAL( eve::clear_ignore(data, eve::if_{mask}), eve::logical_and(data, mask) );
  TTS_EQUAL( eve::clear_ignore(data, eve::if_{true}), data );
  TTS_EQUAL( eve::clear_ignore(data, eve::if_{false}), eve::false_(eve::as(data)) );
};

TTS_CASE("Check behavior of clear_ignore(scalar)")
{
  TTS_EQUAL( eve::clear_ignore(true, eve::ignore_first(1)), false );
  TTS_EQUAL( eve::clear_ignore(true, eve::ignore_first(0)), true );
  TTS_EQUAL( eve::clear_ignore(true, eve::ignore_last(1)), false );
  TTS_EQUAL( eve::clear_ignore(true, eve::keep_first(0)), false );
  TTS_EQUAL( eve::clear_ignore(true, eve::keep_first(1)), true );
  TTS_EQUAL( eve::clear_ignore(true, eve::keep_last(1)), true );
  TTS_EQUAL( eve::clear_ignore(true, eve::ignore_all), false );
  TTS_EQUAL( eve::clear_ignore(true, eve::ignore_none), true );
  TTS_EQUAL( eve::clear_ignore(true, eve::if_{true}), true );
  TTS_EQUAL( eve::clear_ignore(true, eve::if_{false}), false );
  TTS_EQUAL( eve::clear_ignore(false, eve::ignore_none), false );

  using l_t = eve::logical<std::int32_t>;
  TTS_EQUAL( eve::clear_ignore(l_t{true}, eve::keep_first(0)), l_t{false} );
  TTS_EQUAL( eve::clear_ignore(l_t{true}, eve::keep_first(1)), l_t{true} );
  TTS_EQUAL( eve::clear_ignore(l_t{true}, eve::if_{l_t{false}}), l_t{false} );
};
