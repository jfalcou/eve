//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/utility/as.hpp>
#include <eve/concept/memory.hpp>
#include <eve/concept/vectorizable.hpp>
#include <eve/detail/category.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/detail/intrinsic_wrappers/riscv/rvv_common_masks.hpp>
#include <eve/module/core/decorator/safe.hpp>
#include <eve/module/core/regular/unalign.hpp>

EVE_NAMESPACE::_
{

// Undefined values are undefined
template<arithmetic_scalar_value T, width_type N, typename PtrTy>
wide<T, N> perform_load(logical<wide<T, N>> mask, as<wide<T, N>>, PtrTy p)
{
  constexpr auto c = categorize<wide<T, N>>();
       if constexpr( match(c, category::size8_)  ) return __riscv_vle8(mask, p, N);
  else if constexpr( match(c, category::size16_) ) return __riscv_vle16(mask, p, N);
  else if constexpr( match(c, category::size32_) ) return __riscv_vle32(mask, p, N);
  else if constexpr( match(c, category::size64_) ) return __riscv_vle64(mask, p, N);
}

template<typename T, width_type N, simd_compatible_ptr<wide<T, N>> Ptr>
wide<T, N> load_plain(rvv_, Ptr p, as<wide<T, N>> tgt) noexcept
  requires rvv_abi<abi_t<T, N>>
{
  return perform_load(rvv_true<T, N>(), tgt, unalign(p));
}

template<typename T, width_type N>
wide<T, N> load_masked(rvv_, logical<wide<T, N>> m, T const* p, as<wide<T, N>> tgt) noexcept
  requires rvv_abi<abi_t<T, N>>
{
  return perform_load(m, tgt, p);
}

template<typename T, width_type N>
wide<T, N> load_masked_with_alternative(rvv_,
                                        logical<wide<T, N>> m,
                                        wide<T, N>          alt,
                                        T const*            p,
                                        as<wide<T, N>>) noexcept
  requires rvv_abi<abi_t<T, N>>
{
  constexpr auto c = categorize<wide<T, N>>();
       if constexpr( match(c, category::size8_)  ) return __riscv_vle8_tumu(m, alt, p, N);
  else if constexpr( match(c, category::size16_) ) return __riscv_vle16_tumu(m, alt, p, N);
  else if constexpr( match(c, category::size32_) ) return __riscv_vle32_tumu(m, alt, p, N);
  else if constexpr( match(c, category::size64_) ) return __riscv_vle64_tumu(m, alt, p, N);
}

}
