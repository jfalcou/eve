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
#include <eve/forward.hpp>
#include <eve/utility/pattern.hpp>

EVE_NAMESPACE::_
{
template<typename T, width_type N, shuffle_pattern Pattern, callable_options O>
 auto
basic_shuffle_(EVE_REQUIRES(sve_),
               O const&,
               wide<T, N> const& v,
               Pattern const& p) requires sve_abi<abi_t<T, N>>
{
  constexpr auto sz = Pattern::size();
  using that_t      = as_wide_t<wide<T, N>, sz>;

  // We're swizzling so much we aggregate the output
  if constexpr( aggregated_abi<that_t> ) { return aggregate_shuffler(v, p); }
  else
  {
    using idx_t = as_wide_t<wide<as_integer_t<T, unsigned>, N>, sz>;
    return that_t{svtbl(v, as_indexes<idx_t>(p))};
  }
}
}
