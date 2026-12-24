//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/arch.hpp>

TTS_CASE("register_count has the target architecture's general register count")
{
#if defined(SPY_ARCH_IS_AMD64) && defined(__APX_F__)
  TTS_CONSTEXPR_EQUAL(eve::register_count::general, std::size_t{32});
#elif defined(SPY_ARCH_IS_AMD64)
  TTS_CONSTEXPR_EQUAL(eve::register_count::general, std::size_t{16});
#elif defined(SPY_ARCH_IS_X86)
  TTS_CONSTEXPR_EQUAL(eve::register_count::general, std::size_t{8});
#elif defined(SPY_ARCH_IS_ARM) && (defined(__aarch64__) || defined(_M_ARM64))
  TTS_CONSTEXPR_EQUAL(eve::register_count::general, std::size_t{31});
#elif defined(SPY_ARCH_IS_ARM)
  TTS_CONSTEXPR_EQUAL(eve::register_count::general, std::size_t{16});
#elif defined(SPY_ARCH_IS_PPC)
  TTS_CONSTEXPR_EQUAL(eve::register_count::general, std::size_t{32});
#elif defined(SPY_ARCH_IS_RISCV) && defined(__riscv_e)
  TTS_CONSTEXPR_EQUAL(eve::register_count::general, std::size_t{16});
#elif defined(SPY_ARCH_IS_RISCV)
  TTS_CONSTEXPR_EQUAL(eve::register_count::general, std::size_t{32});
#elif defined(SPY_ARCH_IS_WASM)
  TTS_CONSTEXPR_EQUAL(eve::register_count::general, std::size_t{16});
#endif
};

TTS_CASE("register_count has the target architecture's vector and predicate register counts")
{
  if constexpr( eve::current_api == eve::undefined_simd )
  {
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{0});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{0});
  }
  else
  {
#if defined(SPY_ARCH_IS_AMD64) && defined(__AVX512F__)
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{32});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{8});
#elif defined(SPY_ARCH_IS_AMD64)
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{16});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{0});
#elif defined(SPY_ARCH_IS_X86) && defined(__AVX512F__)
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{8});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{8});
#elif defined(SPY_ARCH_IS_X86)
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{8});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{0});
#elif defined(__ARM_FEATURE_SVE)
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{32});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{16});
#elif defined(__aarch64__) || defined(_M_ARM64)
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{32});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{0});
#elif defined(SPY_ARCH_IS_ARM)
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{16});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{0});
#elif defined(SPY_SIMD_IS_PPC_VSX)
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{64});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{0});
#elif defined(SPY_ARCH_IS_PPC)
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{32});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{0});
#elif defined(SPY_ARCH_IS_RISCV)
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{32});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{0});
#elif defined(SPY_SIMD_IS_WASM)
    TTS_CONSTEXPR_EQUAL(eve::register_count::simd, std::size_t{16});
    TTS_CONSTEXPR_EQUAL(eve::register_count::predicate, std::size_t{0});
#endif
  }
};
