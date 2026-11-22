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
#include <eve/module/core/decorator/core.hpp>

EVE_NAMESPACE
{

  template<typename Options>
  struct negabsmin_t : tuple_callable<negabsmin_t, Options, numeric_option, pedantic_option, saturated_option>
  {
    template<eve::value T0, value T1, value... Ts>
    requires(eve::same_lanes_or_scalar<T0, T1, Ts...>)
    EVE_ABI constexpr common_value_t<T0, T1, Ts...> operator()(T0 t0, T1 t1, Ts...ts) const noexcept
    {
      return EVE_DISPATCH_CALL(t0,  t1, ts...);
    }

    template<eve::non_empty_product_type Tup>
    requires(eve::same_lanes_or_scalar_tuple<Tup>)
    EVE_ABI constexpr
    kumi::apply_traits_t<eve::common_value,Tup>
    operator()(Tup t) const noexcept { return EVE_DISPATCH_CALL(t); }

    EVE_CALLABLE_OBJECT(negabsmin_t, negabsmin_);
  };

//================================================================================================
//! @addtogroup eve_core_arithmetic
//! @{
//!   @var negabsmin
//!   @brief `tuple_callable` computing the negated absolute value of the minimal element.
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
//!      constexpr auto negabsmin(eve::value auto x, eve::value auto ... xs)                 noexcept; // 1
//!      constexpr auto negabsmin(eve::non_empty_product_type auto const& tup)              noexcept; // 2
//!
//!      // Lanes masking
//!      constexpr auto negabsmin[conditional_expr auto c](/* any of the above overloads */) noexcept; // 3
//!      constexpr auto negabsmin[logical_value auto m](/* any of the above overloads */)    noexcept; // 3
//!
//!      // Semantic options
//!      constexpr auto negabsmin[saturated](/* any of the above overloads */)               noexcept; // 4
//!
//!      // Exclusive Semantic options - Only one of those can be set at once
//!      constexpr auto negabsmin[pedantic](/* any of the above overloads */)                noexcept; // 5.1
//!      constexpr auto negabsmin[numeric ](/* any of the above overloads */)                noexcept; // 5.2
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x`,  `...xs`: [real](@ref eve::value) arguments.
//!     * `tup`: [non empty tuple](@ref kumi::concepts::non_empty_product_type "eve::non_empty_product_type") of arguments.
//!     * `c`: [Conditional expression](@ref eve::conditional_expr) masking the operation.
//!     * `m`: [Logical value](@ref eve::logical_value) masking the operation.
//!
//!    **Return value**
//!
//!       The negated absolute value of the minimal element is returned.
//!         1. If any element of the inputs is a NaN the corresponding output element is system-dependent
//!         2. equivalent to the call on the elements of the tuple.
//!         3. [The operation is performed conditionally](@ref conditional)
//!         4. computation internally uses `abs[saturated]` instead of `abs`
//!         5. with `numeric` (resp. `pedantic`) `min[numeric]` (5.1) (resp. `min[pedantic]` (5.2))
//!            is used internally
//!
//!  @groupheader{Example}
//!
//!  @godbolt{doc/core/negabsmin.cpp}
//!
//================================================================================================
  inline constexpr auto negabsmin = functor<negabsmin_t>;
//================================================================================================
//! @}
//================================================================================================
}

#include <eve/module/core/regular/impl/negabsmin.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/regular/impl/simd/x86/negabsmin.hpp>
#endif
