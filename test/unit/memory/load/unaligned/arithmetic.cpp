//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"
#include <eve/module/core.hpp>
#include "unit/memory/page.hpp"

#include <array>
#include <iterator>
#include <list>
#include <sstream>

//==================================================================================================
// Load into wide from a (non-contiguous) range
//==================================================================================================
TTS_CASE_WITH( "Check load to wides from non-contiguous range"
        , eve::test::simd::all_types_wf16
        , tts::ramp(1)
        )
<typename T>(T reference)
{
  std::list<eve::element_type_t<T>> ref_range(T::size());

  std::ptrdiff_t i = 0;
  for(auto &e : ref_range) e = reference.get(i++);

  T from_range(ref_range);

  TTS_EQUAL(from_range, reference);
};

TTS_CASE("Check load from an input iterator does not read past the last lane")
{
  using w_t = eve::wide<int>;

  std::stringstream stream;
  for (int i = 0; i <= w_t::size(); ++i) stream << i << ' ';

  std::istream_iterator<int> it(stream);
  TTS_EQUAL(eve::load(it, eve::as<w_t> {}), w_t([](int i, int) { return i; }));

  int next = -1;
  stream >> next;
  TTS_EQUAL(next, w_t::size());
};

//==================================================================================================
// Load into wide from an unaligned pointer
//==================================================================================================
TTS_CASE_WITH( "Check load to wides from unaligned pointer"
        , eve::test::simd::all_types_wf16
        , tts::ramp(0)
        )
<typename T>(T reference)
{
  using v_t = eve::element_type_t<T>;

  auto [data  ,idx  ] = page<v_t, T::size()>();

  auto* ptr              = &data[idx] - 1;
  auto const* const_ptr  = ptr;

  TTS_EQUAL(T(ptr)                                        , reference         );
  TTS_EQUAL(T(const_ptr)                                  , reference         );
  TTS_EQUAL((eve::load(ptr        , eve::lanes<T::size()>)), reference         );
  TTS_EQUAL((eve::load(const_ptr  , eve::lanes<T::size()>)), reference         );

  if constexpr(T::size() == eve::expected_width_v<v_t>)
  {
    TTS_EQUAL(eve::load(ptr)        , reference );
    TTS_EQUAL(eve::load(const_ptr)  , reference );
  }
};

//==================================================================================================
// Plain char is a type of its own, neither int8_t nor uint8_t, which is what ARM intrinsics take
//==================================================================================================
TTS_CASE("Check load to wides of plain char from aligned and unaligned pointers")
{
  using T = eve::wide<char>;

  auto [data, idx] = page<char, T::size()>();
  auto* ptr        = &data[idx];

  T reference([](auto i, auto) { return static_cast<char>(1 + i); });
  T shifted([](auto i, auto) { return static_cast<char>(i); });

  TTS_EQUAL(eve::load(eve::as_aligned(ptr, eve::lanes<T::size()>)), reference);
  TTS_EQUAL(eve::load(ptr)                                         , reference);
  TTS_EQUAL(eve::load(ptr - 1)                                     , shifted  );
};
