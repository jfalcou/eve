//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/as.hpp>
#include <eve/concept/vectorizable.hpp>
#include <eve/detail/abi.hpp>
#include <eve/config.hpp>
#include <eve/memory/aligned_ptr.hpp>
#include <eve/memory/pointer.hpp>

EVE_NAMESPACE::_
{
  template<typename T, width_type N, simd_compatible_ptr<wide<T, N>> Ptr>
   wide<T, N> load_plain(vsx_, Ptr ptr, as<wide<T, N>>) noexcept
    requires ppc_abi<abi_t<T, N>>
  {
    if constexpr( N * sizeof(T) >= ppc_::bytes )
    {
      if constexpr( std::is_integral_v<T> )
      {
        using type = typename wide<T, N>::storage_type*;
        return vec_vsx_ld(0, type(ptr));
      }
      else
      {
        return vec_vsx_ld(0, ptr);
      }
    }
    else
    {
      typename wide<T, N>::storage_type that{};
      std::memcpy(&that, ptr, N * sizeof(T));
      return that;
    }
  }

  template<typename T, typename U, width_type N, std::ptrdiff_t Lanes>
   wide<T, N> load_plain(vsx_, aligned_ptr<U, Lanes> ptr, as<wide<T, N>>) noexcept
    requires ppc_abi<abi_t<T, N>> && simd_compatible_ptr<aligned_ptr<U, Lanes>, wide<T, N>>
  {
    if constexpr( N * sizeof(T) >= ppc_::bytes )
    {
      if constexpr( std::is_integral_v<T> )
      {
        using type = typename wide<T, N>::storage_type *;
        return vec_vsx_ld(0, type(ptr.get()));
      }
      else
      {
        return vec_vsx_ld(0, ptr.get());
      }
    }
    else
    {
      typename wide<T, N>::storage_type that{};
      std::memcpy(&that, ptr.get(), N * sizeof(T));
      return that;
    }
  }
}
