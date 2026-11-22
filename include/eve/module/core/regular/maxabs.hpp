//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/utility/overload.hpp>
#include <eve/traits/updown.hpp>
#include <eve/module/core/decorator/core.hpp>

EVE_NAMESPACE
{

  template<typename Options>
  struct maxabs_t : tuple_callable<maxabs_t, Options, drastic_option, numeric_option, pedantic_option,
                                                      saturated_option, widen_option>
  {
    template<value... Ts>
    requires(eve::same_lanes_or_scalar<Ts...>)
    EVE_ABI constexpr upgrade_if_t<Options, common_value_t<Ts...>> operator()(Ts...ts) const noexcept
    {
      return EVE_DISPATCH_CALL(ts...);
    }

    template<eve::non_empty_product_type Tup>
    requires(eve::same_lanes_or_scalar_tuple<Tup>)
    EVE_ABI constexpr  upgrade_if_t<Options, kumi::apply_traits_t<eve::common_value,Tup>>
    operator()(Tup t) const noexcept
    { return EVE_DISPATCH_CALL(t); }
    EVE_CALLABLE_OBJECT(maxabs_t, maxabs_);
  };

//================================================================================================
//! @addtogroup eve_core_arithmetic
//! @{
//!   @var maxabs
//!   @brief Computes the maximum  of the absolute value norm  (\f$l_\infty\f$) of its arguments.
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
//!      // Regular overloads
//!      constexpr auto maxabs(eve::value auto x, eve::value auto ... xs)                 noexcept; // 1
//!      constexpr auto maxabs(eve::non_empty_product_type auto const& tup)               noexcept; // 2
//!
//!      // Lanes masking
//!      constexpr auto maxabs[conditional_expr auto c](/* any of the above overloads */) noexcept; // 3
//!      constexpr auto maxabs[logical_value auto m](/* any of the above overloads */)    noexcept; // 3
//!
//!      // Exclusive Semantic options - Only one of those can be set at once
//!      constexpr auto maxabs[pedantic](/* any of the above overloads */)                noexcept; // 4
//!      constexpr auto maxabs[numeric ](/* any of the above overloads */)                noexcept; // 5
//!      constexpr auto maxabs[widen](/* any of the above overloads */)                   noexcept; // 6
//!      constexpr auto maxabs[drastic](/* any of the above overloads */)               noexcept; // 7
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x`, `xs...` : [real](@ref eve::value) arguments
//!     * `tup`: [non empty tuple](@ref kumi::concepts::non_empty_product_type "eve::non_empty_product_type") of arguments.
//!     * `c`: [Conditional expression](@ref eve::conditional_expr) masking the operation.
//!     * `m`: [Logical value](@ref eve::logical_value) masking the operation.
//!
//!    **Return value**
//!
//!     1. the value of the maximum of the absolute values is returned. If one of the elements
//!        is `NaN` the result is system dependent.
//!     2. equivalent to the call on the elements of the tuple.
//!     3. [The operation is performed conditionally](@ref conditional)
//!     4. Ensures conformity to the standard. That is for two parameters to be equivalent to:
//!        `(|x| < |y|) ? |y| : |x|` and this behaviour is also ensured on n parameters calls
//!        as if this scheme was recursively used. If one of the arguments is \f$\pm\infty\f$
//!        returns \f$\infty\f$ even if some other arguments are NaNs.
//!        (with no consideration of `Nans`)
//!     5. `NaNs` are considered less than anything else.
//!     6. compute the upgraded result if available.
//!     7. returns NaN as soon as one of the parameters is a NaN.
//!
//!  @groupheader{Example}
//!  @godbolt{doc/core/maxabs.cpp}
//================================================================================================
  inline constexpr auto maxabs = functor<maxabs_t>;
//================================================================================================
//! @}
//================================================================================================
}

#include <eve/module/core/regular/impl/maxabs.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/regular/impl/simd/x86/maxabs.hpp>
#endif
