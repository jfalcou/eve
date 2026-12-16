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
  template<typename T> using wasm_vector __attribute__((vector_size(16))) = T;

  template<typename T, std::size_t Size> extern no_register<void> wasm_register;

  template<std::size_t S> extern wasm_vector<float > wasm_register<float , S>;
  template<std::size_t S> extern wasm_vector<double> wasm_register<double, S>;

  template<std::signed_integral T> extern wasm_vector<signed char     > wasm_register<T, 1>;
  template<std::signed_integral T> extern wasm_vector<signed short    > wasm_register<T, 2>;
  template<std::signed_integral T> extern wasm_vector<signed int      > wasm_register<T, 4>;
  template<std::signed_integral T> extern wasm_vector<signed long long> wasm_register<T, 8>;

  template<std::unsigned_integral T> extern wasm_vector<unsigned char     > wasm_register<T, 1>;
  template<std::unsigned_integral T> extern wasm_vector<unsigned short    > wasm_register<T, 2>;
  template<std::unsigned_integral T> extern wasm_vector<unsigned int      > wasm_register<T, 4>;
  template<std::unsigned_integral T> extern wasm_vector<unsigned long long> wasm_register<T, 8>;

  template<typename T, std::size_t Size> extern no_register<void> wasm_logical_register;

  template<typename T> extern wasm_vector<unsigned char     > wasm_logical_register<T, 1>;
  template<typename T> extern wasm_vector<unsigned short    > wasm_logical_register<T, 2>;
  template<typename T> extern wasm_vector<unsigned int      > wasm_logical_register<T, 4>;
  template<typename T> extern wasm_vector<unsigned long long> wasm_logical_register<T, 8>;

  template<typename T, width_type N> requires(N <= 16 / sizeof(T))
  extern decltype(wasm_register<T, sizeof(T)>) as_register<T, N, eve::wasm_128_>;

  template<typename T, width_type N> requires(N <= 16 / sizeof(T))
  extern decltype(wasm_logical_register<T, sizeof(T)>) as_logical_register<T, N, eve::wasm_128_>;
}
