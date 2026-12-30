//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/traits/overload.hpp>
#include <eve/module/core/decorator/core.hpp>
#include <eve/module/core/detail/modular.hpp>

EVE_NAMESPACE
{
  template<typename Options>
  struct div_t : tuple_callable<div_t, Options, saturated_option, upward_option, downward_option,
                                to_nearest_option, toward_zero_option, upper_option,
                                lower_option, strict_option, left_option,
                                right_option, mod_option>
  {
    template<value T0, value... Ts>
    EVE_ABI upgrade_if_t<Options, common_value_t<T0, Ts...>> constexpr operator()(T0 v0, Ts... vs) const noexcept
      requires (eve::same_lanes_or_scalar<T0, Ts...> && (sizeof...(Ts) < 2))
    {
      return EVE_DISPATCH_CALL(v0, vs...);
    }

    template<value... Ts>
    EVE_ABI upgrade_if_t<Options, common_value_t<Ts...>> constexpr operator()(Ts...ts) const noexcept
      requires (eve::same_lanes_or_scalar<Ts...> && (sizeof...(Ts) > 2) && !Options::contains(lower) && !Options::contains(upper))
    {
      return EVE_DISPATCH_CALL(ts...);
    }

    template<eve::non_empty_product_type Tup>
    EVE_ABI constexpr upgrade_if_t<Options, kumi::apply_traits_t<eve::common_value,Tup>>
    operator()(Tup const& t) const noexcept
      requires (eve::same_lanes_or_scalar_tuple<Tup> && (Tup::size() <= 2))
    {
      return EVE_DISPATCH_CALL(t);
    }

    template<eve::non_empty_product_type Tup>
    EVE_ABI constexpr upgrade_if_t<Options, kumi::apply_traits_t<eve::common_value,Tup>>
    operator()(Tup const& t) const noexcept
      requires (eve::same_lanes_or_scalar_tuple<Tup> && (Tup::size() > 2) && !Options::contains(lower) && !Options::contains(upper))
    {
      return EVE_DISPATCH_CALL(t);
    }

    EVE_CALLABLE_OBJECT(div_t, div_);
  };

//================================================================================================
//! @addtogroup eve_core_arithmetic
//! @{
//!   @var div
//!   @brief `elementwise_callable` object computing the  division of multiple values.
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
//!      constexpr auto div(value auto x, value auto ... xs)                          noexcept; // 1
//!      constexpr auto div(eve::non_empty_product_type auto const& tup)             noexcept; // 2
//!
//!      // Lanes masking
//!      constexpr auto div[conditional_expr auto c](/*any of the above overloads*/)  noexcept; // 3
//!      constexpr auto div[logical_value auto m](/*any of the above overloads*/)     noexcept; // 3
//!
//!      // Semantic exclusive options
//!      constexpr auto div[upward](/*any of the above overloads*/)                   noexcept; // 4
//!      constexpr auto div[downward](/*any of the above overloads*/)                 noexcept; // 4
//!      constexpr auto div[toward_zero](/*any of the above overloads*/)              noexcept; // 4
//!      constexpr auto div[to_nearest](/*any of the above overloads*/)               noexcept; // 4
//!      constexpr auto div[lower](/*any of the above overloads*/)                    noexcept; // 5
//!      constexpr auto div[upper](/*any of the above overloads*/)                    noexcept; // 6
//!      constexpr auto div[lower][srict](/*any of the above overloads*/)             noexcept; // 5
//!      constexpr auto div[upper][srict](/*any of the above overloads*/)             noexcept; // 6
//!
//!      // Semantic options
//!      constexpr auto div[right](/*any of the above overloads*/)                    noexcept; // 1
//!      constexpr auto div[saturated](integral_value auto x, integral_value auto y)) noexcept; // 7
//!      constexpr auto div[left](/*any of the above overloads*/)                     noexcept; // 8
//!      constexpr auto div[mod = p](/*any of the above overloads*/)                  noexcept; // 9
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x`, `...xs`: [real](@ref eve::value) arguments.
//!     * `tup`: [non empty tuple](@ref kumi::concepts::non_empty_product_type) of arguments.
//!     * `c`: [Conditional expression](@ref eve::conditional_expr) masking the operation.
//!     * `m`: [Logical value](@ref eve::logical_value) masking the operation.
//!
//!    **Return value**
//!
//!      1. If the arguments are \f$(x_i)_{0\le i\le n}\f$ The value of \f$x/\prod_1^n x_i\f$
//!      is returned.
//!      2. equivalent to the call on the elements of the tuple.
//!      3. [The operation is performed conditionally](@ref conditional)
//!      4. If `z` denotes the prduct of the `xs`, the call `div[o](x, xs...)` produces:
//!
//!           * `eve::trunc(div(x, z))`, if `d` is `toward_zero`.
//!           * `eve::floor(div(x, z))`, if `d` is `downward`.
//!           * `eve::ceil(div(x,  z))`, if `d` is `upward`.
//!           * `eve::nearest(div(x, z))`, if `d` is `to_nearest`.
//!      5. The floating division is computed in a rounding mode such that the result is guaranteed
//!       to be less or equal to the exact one (except for Nans).Combined with `strict` the option
//!       ensures  generally faster computation, but strict inequality.
//!      6. The floating division is computed in a rounding mode such that the result is guaranteed
//!       to be greater or equal to the exact one (except for Nans). Combined with `strict` the option
//!       ensures generally faster computation, but strict inequality.
//!      7. computes the saturated division of `x` by  `y`.
//!         The result is always defined even if the denominator is 0.
//!      8. `div[left](a, b)` is semantically equivalent to  `div(b, a)`
///!
//!         The relevant cases are just in fact the division by 0 for integral types
//!         in which case the result is [`eve::valmin(as(x))`](@ref valmin) or
//!         [`valmax(as(x))`](ref eve::valmax) according to the dividend sign, and
//!         the division of [`valmin(as(x))`](@ref valmin)
//!         by -1 that produces [`valmax(as(x))`](@ref valmax).
//!      9. compute the result in modular arithmetic. the parameters must be positive flint
//!        and less than the modulus. The modulus itself must be less than maxflint.
//!
//!    @note
//!      * With two parameters, the call `div(x, y)` is equivalent to `x / y`
//!        if `x` or  `y` is an  [simd value](@ref eve::simd_value).
//!
//!      * Although the infix notation with `/` is supported for
//!        two parameters, the `/` operator on
//!        standard scalar types is the original one and so can lead to automatic promotion.
//!
//!  @groupheader{Example}
//!  @godbolt{doc/core/div.cpp}
//================================================================================================
  inline constexpr auto div = functor<div_t>;
//================================================================================================
//! @}
//================================================================================================
}

#include <eve/module/core/regular/impl/div.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/regular/impl/simd/x86/div.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/module/core/regular/impl/simd/ppc/div.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/neon/div.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/sve/div.hpp>
#endif

#if defined(EVE_INCLUDE_RISCV_HEADER)
#  include <eve/module/core/regular/impl/simd/riscv/div.hpp>
#endif

#if defined(EVE_INCLUDE_WASM_HEADER)
#  include <eve/module/core/regular/impl/simd/wasm/div.hpp>
#endif
