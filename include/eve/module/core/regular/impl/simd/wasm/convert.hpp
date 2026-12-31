//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/utility/as.hpp>
#include <eve/concept/value.hpp>
#include <eve/detail/category.hpp>
#include <eve/detail/implementation.hpp>

EVE_NAMESPACE::_
{
  template<width_type N, std::signed_integral U>
  wide<U, N> convert_by_halves(wide<double, N> v, as<U>) noexcept
  {
    auto const t  = wasm_f64x2_trunc(v);
    auto const hi = wasm_f64x2_floor(wasm_f64x2_mul(t, wasm_f64x2_const_splat(0x1p-32)));
    auto const lo = wasm_f64x2_sub(t, wasm_f64x2_mul(hi, wasm_f64x2_const_splat(0x1p32)));

    return wasm_i32x4_shuffle(wasm_u32x4_trunc_sat_f64x2_zero(lo), wasm_i32x4_trunc_sat_f64x2_zero(hi), 0, 4, 1, 5);
  }

  template<width_type N, arithmetic_scalar_value U>
  wide<U, N> convert_impl(EVE_REQUIRES(simd128_), wide<double, N> v, as<U> tgt) noexcept
    requires wasm_abi<abi_t<double, N>>
  {
    constexpr auto c_o = categorize<wide<U, N>>();

    if      constexpr( std::same_as<U, float16_t>    ) return convert_impl(EVE_TARGETS(cpu_), v, tgt);
    else if constexpr( c_o == category::float32x4    ) return wasm_f32x4_demote_f64x2_zero(v);
    else if constexpr( c_o == category::int32x4      ) return wasm_i32x4_trunc_sat_f64x2_zero(v);
    else if constexpr( c_o == category::uint32x4     ) return wasm_u32x4_trunc_sat_f64x2_zero(v);
    else if constexpr( c_o == category::int64x2      ) return convert_by_halves(v, tgt);
    else if constexpr( match(c_o, category::size64_) ) return map(convert, v, tgt);
    else                                               return convert(convert(v, as<std::int32_t> {}), tgt);
  }

  template<width_type N, arithmetic_scalar_value U>
  wide<U, N> convert_impl(EVE_REQUIRES(simd128_), wide<double, N> v, as<U> tgt) noexcept
    requires(N == 4 && sizeof(U) == 4)
  {
    auto [l, h] = v.slice();
    return wasm_i64x2_shuffle(convert(l, tgt).storage(), convert(h, tgt).storage(), 0, 2);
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
    else if constexpr( c_o == category::int64x2     ) return convert(convert(v, as<double> {}), tgt);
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

  template<integral_scalar_value T, width_type N, integral_scalar_value U>
  wide<U, N> convert_saturated(EVE_REQUIRES(simd128_), wide<T, N> v, as<U> tgt) noexcept
  {
    using m_t = _::conditional_t<std::signed_integral<T>, std::int16_t, std::uint16_t>;

    if constexpr( sizeof(T) == 8 || sizeof(U) >= sizeof(T) || (std::unsigned_integral<T> && std::signed_integral<U>) )
    {
      return convert_saturated(EVE_TARGETS(cpu_), v, tgt);
    }
    else if constexpr( aggregated_abi<abi_t<U, N>> )
    {
      auto [lo, hi] = v.slice();
      return wide<U, N> {convert[saturated](lo, tgt), convert[saturated](hi, tgt)};
    }
    else if constexpr( sizeof(T) == 4 * sizeof(U) ) return convert[saturated](convert[saturated](v, as<m_t> {}), tgt);
    else
    {
      v128_t a, b;
      if constexpr( wide<T, N>::size() * sizeof(T) > 16 )
      {
        auto [lo, hi] = v.slice();
        a             = lo;
        b             = hi;
      }
      else a = b = v;

      if      constexpr( sizeof(T) == 2 && std::signed_integral<U> ) return wasm_i8x16_narrow_i16x8(a, b);
      else if constexpr( sizeof(T) == 4 && std::signed_integral<U> ) return wasm_i16x8_narrow_i32x4(a, b);
      else if constexpr( sizeof(T) == 2 && std::signed_integral<T> ) return wasm_u8x16_narrow_i16x8(a, b);
      else if constexpr( sizeof(T) == 4 && std::signed_integral<T> ) return wasm_u16x8_narrow_i32x4(a, b);
      else if constexpr( sizeof(T) == 2 )
      {
        auto const m = wasm_u16x8_splat(0xFF);
        return wasm_u8x16_narrow_i16x8(wasm_u16x8_min(a, m), wasm_u16x8_min(b, m));
      }
      else
      {
        auto const m = wasm_u32x4_splat(0xFFFF);
        return wasm_u16x8_narrow_i32x4(wasm_u32x4_min(a, m), wasm_u32x4_min(b, m));
      }
    }
  }
}
