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

template<arithmetic_scalar_value U, width_type N>
 wide<U, N> convert_impl(EVE_REQUIRES(vsx_), wide<double, N> v, as<U> tgt) noexcept
requires ppc_abi<abi_t<double, N>>
{
  constexpr auto c_o = categorize<wide<U, N>>();
  auto           r   = v.storage();

  if constexpr( c_o == category::int64x2 ) return vec_cts(r, 0);
  else if constexpr( c_o == category::uint64x2 ) return vec_ctu(r, 0);
  else return map(convert, v, tgt);
}

template<arithmetic_scalar_value U, width_type N>
 wide<U, N> convert_impl(EVE_REQUIRES(vmx_), wide<float, N> v, as<U> tgt) noexcept
requires ppc_abi<abi_t<float, N>>
{
  constexpr auto c_o = categorize<wide<U, N>>();
  auto           r   = v.storage();

  if constexpr( c_o == category::int32x4 ) return vec_cts(r, 0);
  else if constexpr( c_o == category::uint32x4 ) return vec_ctu(r, 0);
  else return map(convert, v, tgt);
}

template<integral_scalar_value T, width_type N, arithmetic_scalar_value U>
 wide<U, N> convert_impl(EVE_REQUIRES(vmx_), wide<T, N> v, as<U> tgt) noexcept
requires ppc_abi<abi_t<T, N>>
{
  if constexpr( std::is_floating_point_v<U> )
  {
    if      constexpr( sizeof(T) == sizeof(U) ) return vec_ctf(v.storage(), 0);
    else if constexpr( sizeof(T) <  sizeof(U) ) return convert(convert(v, as<as_integer_t<U>> {}), tgt);
    else                                        return map(convert, v, tgt);
  }
  else if constexpr( std::is_integral_v<U> )
  {
    // k->2.k integral conversion use interleave
    if constexpr( sizeof(U) / sizeof(T) == 2 ) return convert_integers_interleave(v, tgt);
    // k->2^-n.k integral conversion use computed vec_perm
    else if constexpr( sizeof(T) / sizeof(U) >= 2 ) return convert_integers_shuffle(v, tgt);
    // otherwise, go down convert chains
    else return convert_integers_chain(v, tgt);
  }
  else return map(convert, v, tgt); // fp16
}

template<unsigned_scalar_value T, width_type N, unsigned_scalar_value U>
 logical<wide<U, N>> convert_impl(EVE_REQUIRES(vmx_), logical<wide<T, N>> v, as<logical<U>>) noexcept
{
  using s_t = as<wide<std::make_signed_t<T>, N>>;
  return bit_cast(convert(bit_cast(v, s_t {}), as<std::make_signed_t<U>> {}), as<logical<wide<U, N>>> {});
}

}
