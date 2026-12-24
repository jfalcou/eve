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
basic_shuffle_(EVE_REQUIRES(vmx_),
               O const&,
               wide<T, N> const& v,
               Pattern const&) requires ppc_abi<abi_t<T, N>>
{
  constexpr auto sz = Pattern::size();
  using that_t      = as_wide_t<wide<T, N>, sz>;

  constexpr Pattern q = {};

  // We're swizzling so much we aggregate the output
  if constexpr( aggregated_abi<that_t> ) { return aggregate_shuffler(v, q); }
  else
  {
    using bytes_t = typename that_t::template rebind<std::uint8_t, 16>;
    that_t that =
        vec_perm(v.storage(), v.storage(), as_bytes<wide<T, N>>(q, as<bytes_t>()).storage());

    return process_zeros(that, q);
  }
}
}
