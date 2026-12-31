//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/abi.hpp>
#include <eve/detail/function/simd/common/swizzle_helpers.hpp>
#include <eve/detail/intrinsic_wrappers/builtin_shufflevector.hpp>
#include <eve/forward.hpp>
#include <eve/utility/pattern.hpp>

EVE_NAMESPACE::_
{
  template<typename T, width_type N, shuffle_pattern Pattern, callable_options O>
  auto basic_shuffle_(EVE_REQUIRES(simd128_), O const&, wide<T, N> const& v, Pattern const&)
    requires wasm_abi<abi_t<T, N>>
  {
    constexpr auto sz = Pattern::size();
    using that_t      = as_wide_t<wide<T, N>, sz>;

    if constexpr( aggregated_abi<that_t> ) return aggregate_shuffler(v, Pattern {});
    else
    {
      constexpr auto lanes_of = [](std::ptrdiff_t i)
      {
        constexpr std::ptrdiff_t card = wasm_128_::bytes / sizeof(T);

        if( i >= sz ) return std::ptrdiff_t {-1};
        std::ptrdiff_t const idx = Pattern {}(i, sz);
        return idx < 0 ? card : idx;
      };

      return that_t(builtin_shufflevector<lanes_of>(v.storage(), wide<T, N> {0}.storage()));
    }
  }
}
