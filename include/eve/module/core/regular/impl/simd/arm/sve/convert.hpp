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
#include <eve/detail/intrinsic_wrappers/arm/sve/sve_true.hpp>
#include <eve/types/float16.hpp>

EVE_NAMESPACE::_
{
// clang rejects the overloaded svunpklo on a fixed-length svuint8_t as ambiguous with
// svunpklo(svbool_t)
template<typename T, width_type N>
auto sve_unpacklo(wide<T, N> v) noexcept
{
  if constexpr( match(categorize<wide<T, N>>(), category::uint8) ) return svunpklo_u16(v);
  else                                                            return svunpklo(v);
}

template<typename T, width_type N>
auto sve_unpackhi(wide<T, N> v) noexcept
{
  if constexpr( match(categorize<wide<T, N>>(), category::uint8) ) return svunpkhi_u16(v);
  else                                                            return svunpkhi(v);
}

template<scalar_value U, width_type N>
 wide<U, N> convert_impl(EVE_REQUIRES(sve_), wide<float, N> v, as<U> tgt) noexcept
requires sve_abi<abi_t<float, N>>
{
  constexpr auto c_o = categorize<wide<U, N>>();

  auto const mask = sve_true<float>();

  auto from_f32 = [&](auto w)
  {
         if constexpr( std::same_as<U, double>        ) return svcvt_f64_z(mask, w);
    else if constexpr( std::same_as<U, std::int64_t>  ) return svcvt_s64_z(mask, w);
    else if constexpr( std::same_as<U, std::uint64_t> ) return svcvt_u64_z(mask, w);
  };

  auto sve_split = [&](auto w)
  {
    if constexpr(N == 1)
    {
      return wide<U, N>{from_f32(w)};
    }
    else
    {
      // SVE convert to larger types one every two lanes so we need to move data around
      // As the data end up in the lower level of the register, we use it directly without
      // needing an extra svext.
      using idx_t = wide<std::uint32_t, N>;
      auto const ll = svtbl(w, idx_t {[](auto i) { return i / 2; }});
      auto const hh = svtbl(w, idx_t {[](auto i, auto c) { return i / 2 + c / 2; }});

      using t_t = wide<U, N / 2>;
      return wide<U, N>(t_t {from_f32(ll)}, t_t {from_f32( hh)});
    }
  };

       if constexpr( sizeof(U) == 8               ) return sve_split(v);
  else if constexpr( match(c_o, category::int32)  ) return svcvt_s32_z(mask, v);
  else if constexpr( match(c_o, category::uint32) ) return svcvt_u32_z(mask, v);
  else                                              return convert_impl(EVE_TARGETS(cpu_), v, tgt);
}

template<integral_scalar_value T, integral_scalar_value U, width_type N>
 wide<U, N> convert_impl(EVE_REQUIRES(sve_), wide<T, N> v, as<U> tgt) noexcept
requires sve_abi<abi_t<T, N>>
{
  if constexpr( sizeof(U) > 2 * sizeof(T) || sizeof(T) > 2 * sizeof(U) )
  {
    return convert_integers_chain(v, tgt);
  }
  else if constexpr( aggregated_abi<wide<U, N>> )
  {
    using h_t = wide<U, N / 2>;
    return wide<U, N>{h_t{sve_unpacklo(v)}, h_t{sve_unpackhi(v)}};
  }
  else if constexpr( sizeof(T) > sizeof(U) )
  {
    auto parts = bit_cast(v, as<wide<U, N * 2>> {});
    return svuzp1(parts, parts);
  }
  else return sve_unpacklo(v);
}

template<scalar_value T, scalar_value U, width_type N>
 logical<wide<U, N>> convert_impl(EVE_REQUIRES(sve_), logical<wide<T, N>> v, as<logical<U>> tgt) noexcept
{
  using out_t = logical<wide<U, N>>;

  if constexpr( sizeof(U) > 2 * sizeof(T) )
  {
    return convert(convert(v, as<logical<make_integer_t<sizeof(T) * 2, signed>>> {}), tgt);
  }
  else if constexpr( sizeof(T) > 2 * sizeof(U) )
  {
    return convert(convert(v, as<logical<make_integer_t<sizeof(T) / 2, signed>>> {}), tgt);
  }
  else if constexpr( sizeof(U) > sizeof(T) )
  {
    if constexpr( aggregated_abi<wide<T, N>> )
    {
      return out_t {convert(v.slice(lower_), tgt), convert(v.slice(upper_), tgt)};
    }
    else if constexpr( aggregated_abi<out_t> )
    {
      using h_t = logical<wide<U, N / 2>>;
      return out_t {h_t {svunpklo_b(v)}, h_t {svunpkhi_b(v)}};
    }
    else return svunpklo_b(v);
  }
  else
  {
    if constexpr( aggregated_abi<out_t> )
    {
      return out_t {convert(v.slice(lower_), tgt), convert(v.slice(upper_), tgt)};
    }
    else if constexpr( aggregated_abi<wide<T, N>> ) return svuzp1_b8(v.slice(lower_), v.slice(upper_));
    else                                            return svuzp1_b8(v, v);
  }
}
}
