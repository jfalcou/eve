//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/utility/as.hpp>
#include <eve/concept/vectorizable.hpp>
#include <eve/config.hpp>
#include <eve/detail/abi.hpp>
#include <eve/memory/aligned_ptr.hpp>
#include <eve/memory/pointer.hpp>
#include <cstring>

EVE_NAMESPACE::_
{
  template<typename T, width_type N, simd_compatible_ptr<wide<T, N>> Ptr>
  wide<T, N> load_plain(simd128_, Ptr ptr, as<wide<T, N>> tgt) noexcept
    requires wasm_abi<abi_t<T, N>>
  {
    if      constexpr( !std::is_pointer_v<Ptr> )           return load_plain(simd128_ {}, ptr.get(), tgt);
    else if constexpr( N * sizeof(T) == wasm_128_::bytes ) return wasm_v128_load(ptr);
    else
    {
      typename wide<T, N>::storage_type that {};
      std::memcpy(&that, ptr, N * sizeof(T));
      return that;
    }
  }
}
