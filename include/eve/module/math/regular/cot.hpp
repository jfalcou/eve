//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/math/detail/generic/cot_kernel.hpp>

EVE_NAMESPACE
{
  template<typename Options>
  struct cot_t : elementwise_callable<cot_t, Options, raw_option, fast_option,
                                      quarter_circle_option, half_circle_option,
                                      full_circle_option, medium_option, big_option,
                                      rad_option, radpi_option, deg_option>
  {
    template<eve::floating_value T>
    EVE_ABI constexpr T operator()(T v) const  { return EVE_DISPATCH_CALL(v); }

    EVE_CALLABLE_OBJECT(cot_t, cot_);
  };

//================================================================================================
//! @addtogroup eve_math_trig
//! @{
//! @var cot
//! @brief `elementwise_callable` object computing the cotangent of the input.
//!
//!   @groupheader{Header file}
//!
//!   @code
//!   #include <eve/module/math.hpp>
//!   @endcode
//!
//!   @groupheader{Callable Signatures}
//!
//!   @code
//!   namespace eve
//!   {
//!      // Regular overload
//!      constexpr auto cot(floating_value auto x)                          noexcept; // 1
//!
//!      // Lanes masking
//!      constexpr auto cot[conditional_expr auto c](floating_value auto x) noexcept; // 2
//!      constexpr auto cot[logical_value auto m](floating_value auto x)    noexcept; // 2
//!
//!      // Semantic options
//!      constexpr auto cot[rad](floating_value auto x)                     noexcept; // 1.a
//!      constexpr auto cot[deg](floating_value auto x)                     noexcept; // 1.b
//!      constexpr auto cot[pirad](floating_value auto x)                   noexcept; // 1.c
//!      constexpr auto cot[quarter_circle](floating_value auto x)          noexcept; // 3.a
//!      constexpr auto cot[half_circle](floating_value auto x)             noexcept; // 3.b
//!      constexpr auto cot[full_circle](floating_value auto x)             noexcept; // 3.c
//!   }
//!   @endcode
//!
//! **Parameters**
//!
//!    * `x`: [floating value](@ref eve::floating_value).
//!    * `c`: [Conditional expression](@ref eve::conditional_expr) masking the operation.
//!    * `m`: [Logical value](@ref eve::logical_value) masking the operation.
//!
//! **Return value**
//!
//!    1. Returns the [elementwise](@ref glossary_elementwise) cotangent of the input.
//!       In particular:
//!       1. assume a parameter in radian.
//!       2. assume a parameter in degree.
//!       3. assume a parameter in \f$\pi\f$ multiples. <br>
//!    2. [The operation is performed conditionally](@ref conditional).
//!    3. These are optimized calls providing a balance between speed and range limitation.
//!        1. assumes that the inputs elements  belong to \f$[-\pi/4,\pi/4]\f$ and return NaN outside.
//!        2. assumes that the inputs elements  belong to \f$[-\pi/2,\pi/2]\f$ and return NaN outside.
//!        3. assumes that the inputs elements  belong to \f$[-\pi,\pi]\f$ and return NaN outside.
//!       these options can be combined with the previous ones with ranges adapted to the chosen unity.
//!
//!       In particular:
//!        * If the element is \f$\pm0\f$, \f$\pm\infty\f$ is returned.
//!        * If the element is \f$\pm\infty\f$, Nan is returned.
//!        * If the element is a `Nan`, `Nan` is returned.
//!
//!  @groupheader{External references}
//!   *  [Wolfram MathWorld](https://mathworld.wolfram.com/Cotangent.html)
//!
//!  @groupheader{Example}
//!  @godbolt{doc/math/cot.cpp}
//================================================================================================
  inline constexpr auto cot = functor<cot_t>;
//================================================================================================
//!  @}
//================================================================================================

  namespace _
  {
    template<typename T, callable_options O>
    constexpr T cot_(EVE_REQUIRES(cpu_), O const& o , T const& a0)
    {
      using elt_t = element_type_t<T>;
      if constexpr(std::same_as<eve::element_type_t<T>, eve::float16_t>)
        return eve::_::apply_fp16_as_fp32(eve::cot_kernel[o], a0);
      else if constexpr( O::contains(quarter_circle) ||  O::contains(half_circle) ||  O::contains(full_circle) )
      {
        if constexpr(O::contains(deg))          return cot[o.drop(deg)][radpi](div_180(a0));
        else if constexpr(O::contains(radpi))   return cot[o.drop(radpi)](pi(eve::as<elt_t>())*a0);
        else if constexpr(O::contains(quarter_circle))
        {
          if constexpr(O::contains(raw))          return _::ab_st::raw_xcot(a0)/a0;
          else if constexpr(O::contains(fast))    return _::ab_st::fast_xcot(a0)/a0;
          else
            return cot_kernel[o](a0);
        }
        else if constexpr(O::contains(half_circle))
        {
          if constexpr(O::contains(raw))        return ab_st::pade_xcot22(a0)/a0;
          else if constexpr(O::contains(fast))  return ab_st::pade_xcot42(a0)/a0;
          else                                  return cot_kernel(a0);
        }
        else if constexpr(O::contains(full_circle))
        {
          if constexpr(O::contains(raw)){
            auto t = abs(a0) >= pio_2(as<elt_t>());
            auto ca0 = if_else(t, copysign(pio_2(as(a0)), a0)-a0, a0);
            auto r = ab_st::pade_xcot22(ca0)/a0;
            return if_else(t, rec[pedantic](r), r);
          }
          else if constexpr(O::contains(fast))
          {
            auto t = abs(a0) >= pio_2(as<elt_t>());
            auto ca0 = if_else(t, copysign(pio_2(as(a0)), a0)-a0, a0);
            auto r = ab_st::pade_xcot42(ca0)/a0;
            return if_else(t, rec[pedantic](r), r);
          }
          else return cot_kernel[o](a0);
        }
        else
          return cot_kernel[o](a0);
      }
      else
        return cot_kernel[o](a0);
    }
  }
  constexpr auto cotd = eve::cot[eve::deg];
  constexpr auto cotpi= eve::cot[eve::radpi];

}
