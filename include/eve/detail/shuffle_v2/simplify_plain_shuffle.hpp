//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/pattern.hpp>
#include <eve/detail/shuffle_v2/idxm.hpp>
#include <eve/detail/shuffle_v2/shuffle_v2_helpers.hpp>
#include <eve/utility/overload.hpp>

EVE_NAMESPACE
{

// Part of shuffle_v2 driver that takes a pattern and up to two registers
// and does some canonicalization.
//
// You can read which in shuffle_v2_driver comments.

template<typename Options>
struct simplify_plain_shuffle_t : callable<simplify_plain_shuffle_t, Options>
{
  EVE_CALLABLE_OBJECT(simplify_plain_shuffle_t, simplify_plain_shuffle_);

  template<typename... Args>
  EVE_ABI auto operator()(Args... args) const noexcept
    requires requires { deferred_call(eve::current_api, this->options(), args...); }
  {
    return EVE_DISPATCH_CALL_NT(args...);
  }
};

inline constexpr auto simplify_plain_shuffle = functor<simplify_plain_shuffle_t>;
}

#include <eve/detail/shuffle_v2/simd/common/simplify_plain_shuffle.hpp>
