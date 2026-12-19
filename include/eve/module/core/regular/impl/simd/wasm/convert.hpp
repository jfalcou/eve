//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/as.hpp>
#include <eve/concept/value.hpp>
#include <eve/detail/category.hpp>
#include <eve/detail/implementation.hpp>

EVE_NAMESPACE::_
{
  template<width_type N, arithmetic_scalar_value U>
  wide<U, N> convert_impl(EVE_REQUIRES(simd128_), wide<double, N> v, as<U> tgt) noexcept
    requires wasm_abi<abi_t<double, N>>
  {
    constexpr auto c_o = categorize<wide<U, N>>();

    if      constexpr( std::same_as<U, float16_t>    ) return convert_impl(EVE_TARGETS(cpu_), v, tgt);
    else if constexpr( c_o == category::float32x4    ) return wasm_f32x4_demote_f64x2_zero(v);
    else if constexpr( c_o == category::int32x4      ) return wasm_i32x4_trunc_sat_f64x2_zero(v);
    else if constexpr( c_o == category::uint32x4     ) return wasm_u32x4_trunc_sat_f64x2_zero(v);
    else if constexpr( match(c_o, category::size64_) ) return map(convert, v, tgt);
    else                                               return convert(convert(v, as<std::int32_t> {}), tgt);
  }

  template<width_type N, arithmetic_scalar_value U>
  wide<U, N> convert_impl(EVE_REQUIRES(simd128_), wide<float, N> v, as<U> tgt) noexcept
    requires wasm_abi<abi_t<float, N>>
  {
    constexpr auto c_o = categorize<wide<U, N>>();

    if      constexpr( std::same_as<U, float16_t>   ) return convert_impl(EVE_TARGETS(cpu_), v, tgt);
    else if constexpr( c_o == category::int32x4     ) return wasm_i32x4_trunc_sat_f32x4(v);
    else if constexpr( c_o == category::uint32x4    ) return wasm_u32x4_trunc_sat_f32x4(v);
    else if constexpr( c_o == category::float64x2   ) return wasm_f64x2_promote_low_f32x4(v);
    else if constexpr( sizeof(U) == 8 && N > 2      ) return convert_slice(v, tgt);
    else if constexpr( sizeof(U) == 8               ) return map(convert, v, tgt);
    else                                              return convert(convert(v, as<std::int32_t> {}), tgt);
  }

  template<integral_scalar_value T, width_type N, arithmetic_scalar_value U>
  wide<U, N> convert_impl(EVE_REQUIRES(simd128_), wide<T, N> v, as<U> tgt) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    constexpr auto c_i = categorize<wide<T, N>>();
    constexpr auto c_o = categorize<wide<U, N>>();

    if      constexpr( std::same_as<U, float16_t>                              ) return convert_impl(EVE_TARGETS(cpu_), v, tgt);
    else if constexpr( std::integral<U> && sizeof(T) > sizeof(U)               ) return convert_integers_shuffle(v, tgt);
    else if constexpr( sizeof(T) == 8                                          ) return map(convert, v, tgt);
    else if constexpr( c_i == category::int32x4  && c_o == category::float32x4 ) return wasm_f32x4_convert_i32x4(v);
    else if constexpr( c_i == category::uint32x4 && c_o == category::float32x4 ) return wasm_f32x4_convert_u32x4(v);
    else if constexpr( !wasm_abi<abi_t<U, N>>                                  ) return convert_slice(v, tgt);
    else if constexpr( c_i == category::int32x4  && c_o == category::float64x2 ) return wasm_f64x2_convert_low_i32x4(v);
    else if constexpr( c_i == category::uint32x4 && c_o == category::float64x2 ) return wasm_f64x2_convert_low_u32x4(v);
    else if constexpr( floating_scalar_value<U>                                ) return convert(convert(v, as<std::int32_t> {}), tgt);
    else if constexpr( sizeof(U) / sizeof(T) > 2                               ) return convert_integers_chain(v, tgt);
    else if constexpr( c_i == category::int32x4                                ) return wasm_i64x2_extend_low_i32x4(v);
    else if constexpr( c_i == category::uint32x4                               ) return wasm_u64x2_extend_low_u32x4(v);
    else if constexpr( c_i == category::int16x8                                ) return wasm_i32x4_extend_low_i16x8(v);
    else if constexpr( c_i == category::uint16x8                               ) return wasm_u32x4_extend_low_u16x8(v);
    else if constexpr( c_i == category::int8x16                                ) return wasm_i16x8_extend_low_i8x16(v);
    else if constexpr( c_i == category::uint8x16                               ) return wasm_u16x8_extend_low_u8x16(v);
  }

  template<floating_scalar_value T, width_type N, integral_scalar_value U>
  wide<U, N> convert_saturated(EVE_REQUIRES(simd128_), wide<T, N> v, as<U> tgt) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    constexpr auto c_i = categorize<wide<T, N>>();
    constexpr auto c_o = categorize<wide<U, N>>();

    if      constexpr( c_i == category::float32x4 && c_o == category::int32x4  ) return wasm_i32x4_trunc_sat_f32x4(v);
    else if constexpr( c_i == category::float32x4 && c_o == category::uint32x4 ) return wasm_u32x4_trunc_sat_f32x4(v);
    else if constexpr( c_i == category::float64x2 && c_o == category::int32x4  ) return wasm_i32x4_trunc_sat_f64x2_zero(v);
    else if constexpr( c_i == category::float64x2 && c_o == category::uint32x4 ) return wasm_u32x4_trunc_sat_f64x2_zero(v);
    else                                                                         return convert_saturated(EVE_TARGETS(cpu_), v, tgt);
  }
}
