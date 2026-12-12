//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/as.hpp>
#include <eve/concept/conditional.hpp>
#include <eve/concept/value.hpp>
#include <eve/detail/abi.hpp>
#include <eve/module/core/constant/false.hpp>
#include <eve/module/core/regular/if_else.hpp>
#include <eve/module/core/regular/logical_and.hpp>
#include <eve/module/core/regular/replace.hpp>

#include <cstddef>

EVE_NAMESPACE
{
  namespace _
  {
    struct scalar_ignore_target
    {
      static constexpr std::ptrdiff_t size() noexcept { return 1; }
    };
  }

  //================================================================================================
  //! @addtogroup eve_core_logical
  //! @{
  //!   @var clear_ignore
  //!   @brief Clears the lanes of a logical value that are ignored by a conditional expression.
  //!
  //!   @groupheader{Header file}
  //!
  //!   @code
  //!   #include <eve/module/core.hpp>
  //!   @endcode
  //!
  //!   @groupheader{Callable Signatures}
  //!
  //!   @code
  //!   namespace eve
  //!   {
  //!      template<relaxed_logical_value L, conditional_expr C>
  //!      L clear_ignore(L x, C ignore) noexcept;
  //!   }
  //!   @endcode
  //!
  //!   **Parameters**
  //!
  //!     * `x`: [logical value](@ref eve::logical_value) to clear.
  //!     * `ignore`: [Conditional expression](@ref eve::conditional_expr) selecting the lanes to keep.
  //!
  //!   **Return value**
  //!
  //!     A logical value with the same lanes as `x`, except that every lane ignored by `ignore`
  //!     is set to `false`.
  //!
  //!     For a [relative conditional expression](@ref eve::relative_conditional_expr) this is
  //!     equivalent to `eve::replace_ignored(x, ignore, eve::false_(eve::as(x)))`. Unlike
  //!     `eve::replace_ignored`, it also accepts non-relative conditional expressions (such as
  //!     eve::if_) and scalar logical values.
  //!
  //!   @groupheader{Example}
  //!
  //!   @godbolt{doc/core/clear_ignore.cpp}
  //!
  //================================================================================================
  template<relaxed_logical_value L, conditional_expr C>
  EVE_ABI constexpr L clear_ignore(L x, C ignore) noexcept
  {
    if constexpr( C::is_complete && !C::is_inverted ) return false_(eve::as(x));
    else if constexpr( C::is_complete                    ) return x;
    else if constexpr( simd_value<L> && relative_conditional_expr<C> )
    {
      return replace_ignored(x, ignore, false_(eve::as(x)));
    }
    else if constexpr( simd_value<L> )                  return if_else(ignore, x, false_(eve::as(x)));
    else if constexpr( relative_conditional_expr<C> )
    {
      return x && (ignore.count(eve::as<_::scalar_ignore_target>{}) != 0);
    }
    else                                                  return x && ignore.mask(eve::as(x));
  }
  //================================================================================================
  //! @}
  //================================================================================================
}
