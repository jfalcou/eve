//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/as.hpp>
#include <eve/types/float16.hpp>
#include <eve/concept/value.hpp>
#include <eve/concept/vectorizable.hpp>
#include <eve/detail/category.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/module/core/regular/combine.hpp>
#include <eve/traits/updown.hpp>

EVE_NAMESPACE::_
{
//================================================================================================
// convert[saturated]: floating -> U
//================================================================================================
template<floating_scalar_value In, width_type N, arithmetic_scalar_value Out>
 wide<Out, N> convert_saturated(EVE_REQUIRES(neon128_), wide<In, N> v0, as<Out> tgt) noexcept
  requires arm_abi<abi_t<Out, N>>
{
  constexpr auto c_i = categorize<wide<In, N>>();
  constexpr auto c_o = categorize<wide<Out, N>>();

  // NEON float-to-int conversion intrinsics are saturating by default :
  // https://developer.arm.com/documentation/ddi0596/2021-03/Shared-Pseudocode/Shared-Functions?lang=en#impl-shared.FPToFixed.5
  if      constexpr( c_i == category::float64x1 && c_o == category::int64x1  ) return vcvt_s64_f64(v0);
  else if constexpr( c_i == category::float64x1 && c_o == category::uint64x1 ) return vcvt_u64_f64(v0);
  else if constexpr( c_i == category::float64x2 && c_o == category::int64x2  ) return vcvtq_s64_f64(v0);
  else if constexpr( c_i == category::float64x2 && c_o == category::uint64x2 ) return vcvtq_u64_f64(v0);
  else if constexpr( c_i == category::float32x2 && c_o == category::int32x2  ) return vcvt_s32_f32(v0);
  else if constexpr( c_i == category::float32x2 && c_o == category::uint32x2 ) return vcvt_u32_f32(v0);
  else if constexpr( c_i == category::float32x4 && c_o == category::int32x4  ) return vcvtq_s32_f32(v0);
  else if constexpr( c_i == category::float32x4 && c_o == category::uint32x4 ) return vcvtq_u32_f32(v0);
  else if constexpr( _::supports_fp16_vector_ops )
  {
    if      constexpr( c_i == category::float16x4 && c_o == category::int16x4  ) return vcvt_s16_f16(v0);
    else if constexpr( c_i == category::float16x4 && c_o == category::uint16x4 ) return vcvt_u16_f16(v0);
    else if constexpr( c_i == category::float16x8 && c_o == category::int16x8  ) return vcvtq_s16_f16(v0);
    else if constexpr( c_i == category::float16x8 && c_o == category::uint16x8 ) return vcvtq_u16_f16(v0);
    // emulated fallback
    else return convert_saturated(EVE_TARGETS(cpu_), v0, tgt);
  }
  // emulated fallback
  else return convert_saturated(EVE_TARGETS(cpu_), v0, tgt);
}

//================================================================================================
// convert: float64 -> U
//================================================================================================
  template<width_type N, arithmetic_scalar_value U>
   wide<U, N> convert_impl(EVE_REQUIRES(neon128_), wide<double, N> v, as<U> tgt) noexcept
  requires arm_abi<abi_t<double, N>>
  {
    constexpr auto c_i = categorize<wide<double, N>>();
    constexpr auto c_o = categorize<wide<U, N>>();
    constexpr auto co_f16 = std::same_as<U, eve::float16_t>;

    if constexpr( c_i == category::float64x1 && c_o == category::int64x1   ) return vcvt_s64_f64(v);
    else if constexpr( c_i == category::float64x1 && c_o == category::uint64x1  ) return vcvt_u64_f64(v);
    else if constexpr( c_i == category::float64x1                               ) return map(convert, v, tgt);
    else if constexpr( c_i == category::float64x2 && c_o == category::float32x2 ) return vcvt_f32_f64(v);
    else if constexpr( c_i == category::float64x2 && co_f16                     ) return convert(convert(v, as<float>{}), tgt);
    else if constexpr( c_i == category::float64x2 && c_o == category::int64x2   ) return vcvtq_s64_f64(v);
    else if constexpr( c_i == category::float64x2 && c_o == category::uint64x2  ) return vcvtq_u64_f64(v);
    else if constexpr( c_i == category::float64x2 && c_o == category::int32x2   ) return vmovn_s64(vcvtq_s64_f64(v));
    else if constexpr( c_i == category::float64x2 && c_o == category::uint32x2  ) return vmovn_u64(vcvtq_u64_f64(v));
    else if constexpr( c_i == category::float64x2                               ) return convert(convert(v, as<std::int32_t>()), tgt);
  }

//================================================================================================
// convert: float32 -> U
//================================================================================================
  template<width_type N, arithmetic_scalar_value U>
   wide<U, N> convert_impl(EVE_REQUIRES(neon128_), wide<float, N> v, as<U> tgt) noexcept
  requires arm_abi<abi_t<float, N>>
  {
    constexpr auto c_o   = categorize<wide<U, N>>();
    constexpr auto api64 = current_api >= asimd;
    constexpr auto t_i32 = as<std::int32_t> {};
    constexpr auto t_u32 = as<std::uint32_t> {};

    if constexpr( N <= 2 )
    {
      if constexpr( c_o == category::float64x2 && api64 ) return vcvt_f64_f32(v);
      else if constexpr( c_o == category::int64x2   && api64 ) return convert(convert(v, as<double> {}), tgt);
      else if constexpr( c_o == category::uint64x2  && api64 ) return convert(convert(v, as<double> {}), tgt);
      else if constexpr( c_o == category::int32x2            ) return vcvt_s32_f32(v);
      else if constexpr( c_o == category::uint32x2           ) return vcvt_u32_f32(v);
      else if constexpr( std::same_as<U, eve::float16_t> )
      {
        if constexpr (_::supports_fp16_vector_conversion && (N == 2)) return vcvt_f16_f32(simd_cast(v, as<wide<float>>{}));
        else                                                                 return map(convert, v, tgt);
      }
      else if constexpr( sizeof(U) == 8                      ) return map(convert, v, tgt);
      else if constexpr( match(c_o, category::signed_   )    ) return convert(convert(v, t_i32), tgt);
      else if constexpr( match(c_o, category::unsigned_ )    ) return convert(convert(v, t_u32), tgt);
    }
    else if constexpr( N == 4 )
    {
      constexpr auto t_i16 = as<std::int16_t> {};
      constexpr auto t_u16 = as<std::uint16_t> {};

      if constexpr( c_o == category::int32x4  ) return vcvtq_s32_f32(v);
      else if constexpr( c_o == category::uint32x4 ) return vcvtq_u32_f32(v);
      else if constexpr( std::same_as<U, eve::float16_t> )
      {
        if constexpr (_::supports_fp16_vector_conversion) return vcvt_f16_f32(v);
        else                                                   return map(convert, v, tgt);
      }
      else if constexpr( c_o == category::int16x4  ) return convert(convert(v, t_i32), tgt);
      else if constexpr( c_o == category::uint16x4 ) return convert(convert(v, t_u32), tgt);
      else if constexpr( c_o == category::int8x8   ) return convert(convert(v, t_i16), tgt);
      else if constexpr( c_o == category::uint8x8  ) return convert(convert(v, t_u16), tgt);
      else if constexpr( sizeof(U) == 8            ) return convert_slice(v, tgt);
    }
  }

  //================================================================================================
  // convert: float16 -> U
  //================================================================================================
  template<width_type N, arithmetic_scalar_value U>
   wide<U, N> convert_impl(EVE_REQUIRES(neon128_), wide<eve::float16_t, N> v, as<U> tgt) noexcept
    requires arm_abi<abi_t<eve::float16_t, N>>
  {
    if constexpr (std::same_as<U, float>
                  || ((std::same_as<U, int16_t> || std::same_as<U, uint16_t>) && _::supports_fp16_vector_ops))
    {
      if constexpr (N <= 2)
      {
        auto tmp = convert(simd_cast(v, as<wide<eve::float16_t, 4>>{}), as<U>{});
        return slice(tmp, lower_).storage();
      }
      else if constexpr (N <= 4)
      {
        if      constexpr (std::same_as<U, float>)    return vcvt_f32_f16(v);
        else if constexpr (std::same_as<U, int16_t>)  return vcvt_s16_f16(v);
        else if constexpr (std::same_as<U, uint16_t>) return vcvt_u16_f16(v);
      }
      else if constexpr (N <= 8)
      {
        if      constexpr (std::same_as<U, int16_t>)  return vcvtq_s16_f16(v);
        else if constexpr (std::same_as<U, uint16_t>) return vcvtq_u16_f16(v);
        // Clang is not able to emit fcvtl2 with vcvt_high_f32_f16 in this case. GCC is able to even without it.
        else                                          return convert_slice(v, tgt);
      }
    }
    else                                              return convert(convert(v, as<float>{}), tgt);
  }

//================================================================================================
// convert: (u)int64 -> U
//================================================================================================
  template<integral_scalar_value T, width_type N, arithmetic_scalar_value U>
   wide<U, N> convert_impl(EVE_REQUIRES(neon128_), wide<T, N> v, as<U> tgt) noexcept
  requires arm_abi<abi_t<T, N>> && (sizeof(T) == 8)
  {
    constexpr auto c_i     = categorize<wide<T, N>>();
    constexpr auto c_o     = categorize<wide<U, N>>();
    constexpr auto api_a64 = current_api >= asimd;
    using f32_t            = as<float>;

    if constexpr ( c_i == category::int64x2  && c_o == category::int32x2              ) return vmovn_s64(v);
    else if constexpr ( c_i == category::uint64x2 && c_o == category::uint32x2             ) return vmovn_u64(v);
    else if constexpr ( std::same_as<U, eve::float16_t>                                    ) return convert(convert(v, f32_t {}), tgt);
    else if constexpr ( c_i == category::int64x2  && c_o == category::float64x2 && api_a64 ) return vcvtq_f64_s64(v);
    else if constexpr ( c_i == category::uint64x2 && c_o == category::float64x2 && api_a64 ) return vcvtq_f64_u64(v);
    else if constexpr ( c_i == category::int64x1  && c_o == category::float64x1 && api_a64 ) return vcvt_f64_s64(v);
    else if constexpr ( c_i == category::uint64x1 && c_o == category::float64x1 && api_a64 ) return vcvt_f64_u64(v);
    else if constexpr ( floating_scalar_value<U>                                           ) return map(convert, v, tgt);
    else                                                                                     return convert_integers_chain(v, tgt);
  }

//================================================================================================
// convert: (u)int32 -> U
//================================================================================================
  template<integral_scalar_value T, width_type N, arithmetic_scalar_value U>
   wide<U, N> convert_impl(EVE_REQUIRES(neon128_), wide<T, N> v, as<U> tgt) noexcept
  requires arm_abi<abi_t<T, N>> && (sizeof(T) == 4)
  {
    constexpr auto c_i = categorize<wide<T, N>>();
    constexpr auto c_o = categorize<wide<U, N>>();

    if constexpr( c_i == category::int32x2  && c_o == category::int64x2   ) return vmovl_s32(v);
    else if constexpr( c_i == category::uint32x2 && c_o == category::uint64x2  ) return vmovl_u32(v);
    else if constexpr( c_i == category::int32x2  && c_o == category::int64x1   ) return map(convert, v, tgt);
    else if constexpr( c_i == category::uint32x2 && c_o == category::uint64x1  ) return map(convert, v, tgt);
    else if constexpr( c_i == category::int32x4  && c_o == category::float32x4 ) return vcvtq_f32_s32(v);
    else if constexpr( c_i == category::int32x2  && c_o == category::float32x2 ) return vcvt_f32_s32(v);
    else if constexpr( c_i == category::uint32x4 && c_o == category::float32x4 ) return vcvtq_f32_u32(v);
    else if constexpr( c_i == category::uint32x2 && c_o == category::float32x2 ) return vcvt_f32_u32(v);
    else if constexpr( std::same_as<U, eve::float16_t>                         ) return convert(convert(v, as<float>{}), tgt);
    else if constexpr( c_i == category::int32x4  && c_o == category::int16x4   ) return vmovn_s32(v);
    else if constexpr( c_i == category::uint32x4 && c_o == category::uint16x4  ) return vmovn_u32(v);
    else if constexpr( sizeof(U) == 2                                          ) return convert_integers_shuffle(v, tgt);
    else if constexpr( sizeof(U) == 1                                          ) return convert_integers_chain(v, tgt);
    else if constexpr( std::same_as<double, U>                                 ) return convert(convert(v, as<upgrade_t<T>> {}), tgt);
    else                                                                         return convert_impl(EVE_TARGETS(cpu_), v, tgt);
  }

//================================================================================================
// convert: (u)int16 -> U
  template<integral_scalar_value T, width_type N, arithmetic_scalar_value U>
   wide<U, N> convert_impl(EVE_REQUIRES(neon128_), wide<T, N> v, as<U> tgt) noexcept
  requires arm_abi<abi_t<T, N>> && (sizeof(T) == 2)
  {
    constexpr auto c_o = categorize<wide<U, N>>();
    constexpr auto c_i = categorize<wide<T, N>>();
    using i32_t        = as<std::int32_t>;
    using f32_t        = as<float>;
    using u32_t        = as<std::uint32_t>;

    if constexpr ( std::same_as<double, U>                                 ) return convert(convert(v, f32_t {}), tgt);
    else if constexpr ( sizeof(U) == 8                                          ) return convert_integers_chain(v, tgt);
    else if constexpr ( N == 8 && sizeof(U) == 4                             ) return convert_slice(v, tgt);
    else if constexpr ( c_i == category::int16x4  && c_o == category::float32x4 ) return convert(convert(v, i32_t {}), tgt);
    else if constexpr ( c_i == category::uint16x4 && c_o == category::float32x4 ) return convert(convert(v, u32_t {}), tgt);
    else if constexpr ( std::same_as<U, eve::float16_t> )
    {
      if constexpr (_::supports_fp16_vector_ops)
      {
        if      constexpr ( c_i == category::int16x4  )                           return vcvt_f16_s16(v);
        else if constexpr ( c_i == category::uint16x4 )                           return vcvt_f16_u16(v);
        else if constexpr ( c_i == category::int16x8  )                           return vcvtq_f16_s16(v);
        else if constexpr ( c_i == category::uint16x8 )                           return vcvtq_f16_u16(v);
      }
      else if constexpr (_::supports_fp16_vector_conversion)                      return convert(convert(v, f32_t{}), tgt);
      else                                                                        return map(convert, v, tgt);
    }
    else if constexpr ( c_i == category::int16x8  && c_o == category::int8x8    ) return vmovn_s16(v);
    else if constexpr ( c_i == category::int16x4  && c_o == category::int32x4   ) return vmovl_s16(v);
    else if constexpr ( c_i == category::uint16x8 && c_o == category::uint8x8   ) return vmovn_u16(v);
    else if constexpr ( c_i == category::uint16x4 && c_o == category::uint32x4  ) return vmovl_u16(v);
    else if constexpr ( N < 4 )
    {
      return wide<U, N>(convert(wide<T, 4> {v.storage()}, tgt).slice(lower_).storage());
    }
    else
    {
      // Zero is optimized out by the compiler
      wide<T, 4> base = v.storage(), z {0};
      return wide<U, N> {convert(eve::combine(base, z), tgt).storage()};
    }
  }

//================================================================================================
// convert: (u)int8 -> U
//================================================================================================
  template<integral_scalar_value T, width_type N, arithmetic_scalar_value U>
   wide<U, N> convert_impl(EVE_REQUIRES(neon128_), wide<T, N> v, as<U> tgt) noexcept
  requires arm_abi<abi_t<T, N>> && (sizeof(T) == 1)
  {
    constexpr auto c_o = categorize<wide<U, N>>();
    constexpr auto c_i = categorize<wide<T, N>>();

    if constexpr( c_i == category::int8x8  && c_o == category::int16x8  ) return vmovl_s8(v);
    else if constexpr( c_i == category::uint8x8 && c_o == category::uint16x8 ) return vmovl_u8(v);
    else if constexpr( c_i == category::int8x8  && c_o == category::int16x4  ) return vget_low_s16(vmovl_s8(v));
    else if constexpr( c_i == category::uint8x8 && c_o == category::uint16x4 ) return vget_low_u16(vmovl_u8(v));
    else if constexpr( std::same_as<double, U> && current_api < asimd        ) return map(convert, v, tgt);
    else if constexpr( sizeof(U) != 2                                        ) return convert(convert(v, as<upgrade_t<T>> {}), tgt);
    else return convert_slice(v, tgt);
  }

//================================================================================================
// convert: logical -> logical
//================================================================================================
  template<unsigned_scalar_value T, width_type N, unsigned_scalar_value U>
   logical<wide<U, N>> convert_impl(EVE_REQUIRES(neon128_), logical<wide<T, N>> v, as<logical<U>>) noexcept
  {
    using s_t = as<wide<std::make_signed_t<T>, N>>;
    return bit_cast(convert(bit_cast(v, s_t {}), as<std::make_signed_t<U>> {}), as<logical<wide<U, N>>> {});
  }

}
