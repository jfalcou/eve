//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/config.hpp>
#include <concepts>
#include <cstddef>

EVE_NAMESPACE::_
{
  template<typename T, std::size_t Size> extern no_register<void> wasm_register;

  template<std::size_t S> extern __f32x4 wasm_register<float , S>;
  template<std::size_t S> extern __f64x2 wasm_register<double, S>;

  template<std::signed_integral T> extern __i8x16 wasm_register<T, 1>;
  template<std::signed_integral T> extern __i16x8 wasm_register<T, 2>;
  template<std::signed_integral T> extern __i32x4 wasm_register<T, 4>;
  template<std::signed_integral T> extern __i64x2 wasm_register<T, 8>;

  template<std::unsigned_integral T> extern __u8x16 wasm_register<T, 1>;
  template<std::unsigned_integral T> extern __u16x8 wasm_register<T, 2>;
  template<std::unsigned_integral T> extern __u32x4 wasm_register<T, 4>;
  template<std::unsigned_integral T> extern __u64x2 wasm_register<T, 8>;

  template<typename T, std::size_t Size> extern no_register<void> wasm_logical_register;

  template<typename T> extern __u8x16 wasm_logical_register<T, 1>;
  template<typename T> extern __u16x8 wasm_logical_register<T, 2>;
  template<typename T> extern __u32x4 wasm_logical_register<T, 4>;
  template<typename T> extern __u64x2 wasm_logical_register<T, 8>;

  template<typename T, width_type N> requires(N <= 16 / sizeof(T))
  extern decltype(wasm_register<T, sizeof(T)>) as_register<T, N, eve::wasm_128_>;

  template<typename T, width_type N> requires(N <= 16 / sizeof(T))
  extern decltype(wasm_logical_register<T, sizeof(T)>) as_logical_register<T, N, eve::wasm_128_>;
}
