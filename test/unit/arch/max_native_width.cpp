//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/wide.hpp>

TTS_CASE("Check for 64 bits ABI max native width")
{
  TTS_EQUAL((eve::max_native_width_v<double, eve::arm_64_>), 1);
  TTS_EQUAL((eve::max_native_width_v<float, eve::arm_64_>), 2);
  TTS_EQUAL((eve::max_native_width_v<short, eve::arm_64_>), 4);
  TTS_EQUAL((eve::max_native_width_v<char, eve::arm_64_>), 8);
};

TTS_CASE("Check for 128 bits ABI max native width")
{
  TTS_EQUAL((eve::max_native_width_v<double, eve::arm_128_>), 2);
  TTS_EQUAL((eve::max_native_width_v<float, eve::arm_128_>), 4);
  TTS_EQUAL((eve::max_native_width_v<short, eve::arm_128_>), 8);
  TTS_EQUAL((eve::max_native_width_v<char, eve::arm_128_>), 16);

  TTS_EQUAL((eve::max_native_width_v<double, eve::ppc_>), 2);
  TTS_EQUAL((eve::max_native_width_v<float, eve::ppc_>), 4);
  TTS_EQUAL((eve::max_native_width_v<short, eve::ppc_>), 8);
  TTS_EQUAL((eve::max_native_width_v<char, eve::ppc_>), 16);

  TTS_EQUAL((eve::max_native_width_v<double, eve::wasm_128_>), 2);
  TTS_EQUAL((eve::max_native_width_v<float, eve::wasm_128_>), 4);
  TTS_EQUAL((eve::max_native_width_v<short, eve::wasm_128_>), 8);
  TTS_EQUAL((eve::max_native_width_v<char, eve::wasm_128_>), 16);

  TTS_EQUAL((eve::max_native_width_v<double, eve::x86_128_>), 2);
  TTS_EQUAL((eve::max_native_width_v<float, eve::x86_128_>), 4);
  TTS_EQUAL((eve::max_native_width_v<short, eve::x86_128_>), 8);
  TTS_EQUAL((eve::max_native_width_v<char, eve::x86_128_>), 16);

  TTS_EQUAL((eve::max_native_width_v<double, eve::emulated_>), 2);
  TTS_EQUAL((eve::max_native_width_v<float, eve::emulated_>), 4);
  TTS_EQUAL((eve::max_native_width_v<short, eve::emulated_>), 8);
  TTS_EQUAL((eve::max_native_width_v<char, eve::emulated_>), 16);
};

TTS_CASE("Check for 256 bits ABI max native width")
{
  TTS_EQUAL((eve::max_native_width_v<double, eve::x86_256_>), 4);
  TTS_EQUAL((eve::max_native_width_v<float, eve::x86_256_>), 8);
  TTS_EQUAL((eve::max_native_width_v<short, eve::x86_256_>), 16);
  TTS_EQUAL((eve::max_native_width_v<char, eve::x86_256_>), 32);
};

TTS_CASE("Check for 512 bits ABI max native width")
{
  TTS_EQUAL((eve::max_native_width_v<double, eve::x86_512_>), 8);
  TTS_EQUAL((eve::max_native_width_v<float, eve::x86_512_>), 16);
  TTS_EQUAL((eve::max_native_width_v<short, eve::x86_512_>), 32);
  TTS_EQUAL((eve::max_native_width_v<char, eve::x86_512_>), 64);
};

#include <eve/traits/product_type.hpp>

struct polar_coords : eve::struct_support<polar_coords,float,float>
{};

TTS_CASE("Check eve::max_native_width works for tuples")
{
  using T = kumi::tuple<eve::logical<std::uint32_t>, double>;
  constexpr auto ecl = eve::max_native_width_v<eve::logical<std::uint32_t>>;
  constexpr auto ecd = eve::max_native_width_v<double>;

  TTS_EQUAL(eve::max_native_width_v<T>, std::min(ecl, ecd));
  TTS_EQUAL(eve::max_native_width_v<polar_coords>, eve::max_native_width_v<float>);
};
