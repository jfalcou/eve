//================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/utility/overload.hpp>
#include <eve/module/core.hpp>
#include <eve/module/math/regular/reverse_horner.hpp>
#include <eve/module/math/constant/invlog_10.hpp>
#include <eve/module/math/constant/invlog10_2.hpp>
#include <eve/module/math/constant/maxlog10.hpp>
#include <eve/module/math/constant/minlog10.hpp>
#include <eve/module/math/constant/minlog10denormal.hpp>

EVE_NAMESPACE
{
  template<typename Options>
  struct exp10_t : elementwise_callable<exp10_t, Options, pedantic_option, raw_option, fast_option>
  {
    template<eve::floating_value T>
    EVE_ABI constexpr T operator()(T v) const  { return EVE_DISPATCH_CALL(v); }

    EVE_CALLABLE_OBJECT(exp10_t, exp10_);
  };

//================================================================================================
//! @addtogroup eve_math_exp
//! @{
//! @var exp10
//!
//! @brief Callable object computing  \f$10^x\f$.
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
//!      constexpr auto exp10(floating_value auto x)                          noexcept; // 1
//!
//!      // Lanes masking
//!      constexpr auto exp10[conditional_expr auto c](floating_value auto x) noexcept; // 2
//!      constexpr auto exp10[logical_value auto m](floating_value auto x)    noexcept; // 2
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
//!   1.  Returns the [elementwise](@ref glossary_elementwise) exponential of base 10 of the input.
//!       In particular, for floating inputs:
//!       * If the element is \f$\pm0\f$, \f$1\f$ is returned
//!       * If the element is \f$-\infty\f$, \f$+0\f$ is returned
//!       * If the element is \f$\infty\f$, \f$\infty\f$ is returned
//!       * If the element is a `NaN`, `NaN` is returned
//!
//!  @groupheader{External references}
//!   *  [Wolfram MathWorld](https://mathworld.wolfram.com/ExponentialFunction.html)
//!   *  [DLMF](https://dlmf.nist.gov/4.2)
//!   *  [Wikipedia](https://en.wikipedia.org/wiki/Exponential_function)
//!
//!  @groupheader{Example}
//!  @godbolt{doc/math/exp10.cpp}
//================================================================================================
  inline constexpr auto exp10 = functor<exp10_t>;
//================================================================================================
//!  @}
//================================================================================================

  namespace _
  {
    template<typename T, callable_options O>
    constexpr T exp10_(EVE_REQUIRES(cpu_), O const& o, T x)
    {
       if constexpr(std::same_as<eve::element_type_t<T>, eve::float16_t>)
        return eve::_::apply_fp16_as_fp32(eve::exp10[o], x);
      else if constexpr(O::contains(raw))
      {
        // Schraudolph's algorithm
        using e_t = eve::element_type_t<T>;
        using ui_t  =  eve::as_integer_t<e_t, unsigned>;
        constexpr e_t perturbation = ieee_constant<0x1.e2a8ec9dcd85ep-1, 0x1.e2a8ecp-1>(as<e_t>());
        constexpr e_t mx = eve::maxexponentm1(eve::as<e_t>());
        constexpr auto nb = eve::nbmantissabits(as<e_t>());
        T v = (ui_t(1) << nb)*fma(x, eve::invlog10_2(eve::as<e_t>()),  mx + perturbation);
        auto a = eve::convert(saturate(v, as<ui_t>{}), eve::as<ui_t>());
        return  eve::bit_cast(a, eve::as<T>());
      }
      else
      {
        using elt_t  = element_type_t<T>;

        // Adapt lower bound depending on options
        auto minlogval = [&]()
          {
            if constexpr((eve::platform::supports_denormals) && O::contains(pedantic))
            return minlog10denormal(as(x));
            else
              return minlog10(as(x));
          };

        const T Log10_2hi   = ieee_constant<0x1.3440000000000p-2,  0x1.3400000p-2f >(as(x));
        const T Log10_2lo   = ieee_constant<0x1.3509f79fef312p-18, 0x1.04d4280p-12f>(as(x));
        auto    xltminlog10 = x <= minlogval();
        auto    xgemaxlog10 = x >= maxlog10(as(x));

        // Scalar early returns
        if constexpr( scalar_value<T> )
        {
          if( is_nan(x)   ) return nan(as(x));
          if( xgemaxlog10 ) return inf(as(x));
          if( xltminlog10 ) return zero(as(x));
        }

        auto c = nearest(invlog10_2(as(x)) * x);
        auto k = c;
        x      = fnma(c, Log10_2hi, x);
        x      = fnma(c, Log10_2lo, x);

        if constexpr( std::same_as<elt_t, float> )
        {
          c = inc ( eve::reverse_horner ( x
                                        , T(0x1.26bb1cp+1f), T(0x1.53524cp+1f), T(0x1.046fb4p+1f)
                                        , T(0x1.2bd698p+0f), T(0x1.1559dep-1f), T(0x1.a9bfe2p-3f)
                                        ) * x
                  );
        }
        else if constexpr( std::same_as<elt_t, double> )
        {
          T xx = sqr(x);
          T px = x * eve::reverse_horner( xx
                                        , T(0x1.2b4798e134a01p+11)
                                        , T(0x1.96b7a050349e4p+8)
                                        , T(0x1.77d9474c55934p+3)
                                        , T(0x1.4fd75f3062dd4p-5)
                                        );
          T x2 = px / (eve::reverse_horner( xx
                                          , T(0x1.03f37650df6e2p+11)
                                          , T(0x1.3e05eefd67782p+10)
                                          , T(0x1.545fdce51ca08p+6)
                                          , T(0x1.0p0)
                                          ) - px
                      );
          c = inc(x2 + x2);
        }

        T z;
        if constexpr( simd_value<T> && current_api >= avx512 )
          z = ldexp[if_(!xltminlog10).else_(T(0))](c, k);
        else if constexpr( O::contains(pedantic) ) z = ldexp[pedantic](c, k);
        else
        {
          k = if_else(xltminlog10 || xgemaxlog10 || is_nan(k), zero, k);
          z = ldexp[raw](c, k);
        }

        // SIMD value fixes
        if constexpr( simd_value<T> )
        {
          if constexpr( !(current_api >= avx512) )
          {
            z = if_else(is_nan(x), x, z);
            z = if_else(xltminlog10, zero, z);
          }
          z = if_else(xgemaxlog10, inf(as(x)), z);
        }
        return z;
      }
    }
  }
}
