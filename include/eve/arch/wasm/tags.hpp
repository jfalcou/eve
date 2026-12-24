//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch/cpu/tags.hpp>
#include <eve/config.hpp>
#include <eve/detail/meta.hpp>

EVE_NAMESPACE
{
  struct wasm_128_
  {
    static constexpr std::size_t bits                     = 128;
    static constexpr std::size_t bytes                    = 16;
    static constexpr bool        is_wide_logical          = true;
    static constexpr bool        has_defined_logical_tail = true;
  };

  namespace _
  {
    template<typename T>
    inline constexpr bool use_complete_storage<T, wasm_128_> = ((T::size() * sizeof(typename T::value_type)) >= 16);

    template<typename T>
    inline constexpr width_type max_native_width<T, wasm_128_> = wasm_128_::bytes / sizeof(T);

    template<typename T>
    inline constexpr width_type fundamental_width<T, wasm_128_> = 16 / sizeof(T);
  }

  struct simd128_ : simd_api<simd_, spy::simd128_> { using is_wasm = void; };

  inline constexpr simd128_ simd128 = {};

  template<typename T> concept wasm_abi = _::one_of<T, wasm_128_>;
  template<typename T> concept wasm_tag = requires(T) { typename T::is_wasm; };
}
