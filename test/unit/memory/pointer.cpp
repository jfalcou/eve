//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#include "test.hpp"
#include "tts/tts.hpp"
#include <eve/memory/aligned_ptr.hpp>
#include <eve/memory/pointer.hpp>

#include <array>
#include <cstdint>

TTS_CASE("ptr_cast")
{
  using eve::aligned_ptr;
  alignas(64) std::array<float, 16> data;

  aligned_ptr<float, 4> ptr {data.data()};

  TTS_TYPE_IS(decltype(eve::_::ptr_cast<std::uint32_t>(ptr)), (aligned_ptr<std::uint32_t, 4>));
  TTS_TYPE_IS(decltype(eve::_::ptr_cast<std::uint8_t>(ptr)), (aligned_ptr<std::uint8_t, 16>));
  TTS_TYPE_IS(decltype(eve::_::ptr_cast<std::uint32_t>(data.data())), std::uint32_t*);

  TTS_EQUAL((void*)eve::_::ptr_cast<std::uint8_t>(ptr).get(), (void*)data.data());
  TTS_EQUAL((void*)eve::_::ptr_cast<std::uint32_t>(data.data()), (void*)data.data());
};

TTS_CASE("reduce_alignment keeps the smaller alignment")
{
  using eve::aligned_ptr;
  alignas(64) std::array<float, 16> data;

  aligned_ptr<float, 16> ptr {data.data()};

  TTS_TYPE_IS(decltype(eve::_::reduce_alignment(ptr, eve::lanes<4>)), (aligned_ptr<float, 4>));
  TTS_TYPE_IS(decltype(eve::_::reduce_alignment(ptr, eve::lanes<32>)), (aligned_ptr<float, 16>));
  TTS_TYPE_IS(decltype(eve::_::reduce_alignment(data.data(), eve::lanes<4>)), float*);

  TTS_EQUAL(eve::_::reduce_alignment(ptr, eve::lanes<4>).get(), data.data());
  TTS_EQUAL(eve::_::reduce_alignment(data.data(), eve::lanes<4>), data.data());
};
