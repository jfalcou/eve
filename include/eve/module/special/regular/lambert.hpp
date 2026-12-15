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
#include <eve/module/core.hpp>

EVE_NAMESPACE
{
  template<typename Options>
  struct lambert_t : elementwise_callable<lambert_t, Options>
  {
    template<eve::floating_value T>
    EVE_ABI constexpr
    zipped<T,T> operator()(T v) const noexcept { return EVE_DISPATCH_CALL(v); }

    EVE_CALLABLE_OBJECT(lambert_t, lambert_);
  };

//================================================================================================
//! @addtogroup eve_special
//! @{
//!   @var lambert
//!   @brief Computes the inverse of the function \f$ x \rightarrow xe^x \f$
//!
//!   @groupheader{Header file}
//!
//!   @code
//!   #include <eve/module/special.hpp>
//!   @endcode
//!
//!   @groupheader{Callable Signatures}
//!
//!   @code
//!   namespace eve
//!   {
//!      // Regular overload
//!      constexpr auto lambert(floating_value auto x) ;                        noexcept; // 1
//!
//!      // Lanes masking
//!      constexpr auto lambert[conditional_expr auto c](floating_value auto x) noexcept; // 2
//!      constexpr auto lambert[logical_value auto m](floating_value auto x)    noexcept; // 2
///!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x`: [value](@ref eve::value).
//!     * `c`: [Conditional expression](@ref eve::conditional_expr) masking the operation.
//!     * `m`: [Logical value](@ref eve::logical_value) masking the operation.
//!
//!   **Return value**
//!
//!     1. A tuple of the two branch values of the Lambert function is returned with the following
//!       considerations:
//!        * The branches are not defined for input less than \f$e^{-1}\f$ in that case the values
//!          returned are NaN.
//!        * If the inputs are positive, only one branch exist and the two returned values are equal.
//!     2. [The operation is performed conditionally](@ref conditional).
//!
//!  @groupheader{External references}
//!   *  [Wikipedia: Lambert W function](https://en.wikipedia.org/wiki/Lambert_W_function)
//!   *  [DLMF](https://dlmf.nist.gov/4.13)
//!
//!   @groupheader{Example}
//!   @godbolt{doc/special/lambert.cpp}
//================================================================================================
  inline constexpr auto lambert = functor<lambert_t>;
//================================================================================================
//! @}
//================================================================================================

  namespace _
  {
    template<typename T>
    EVE_ABI constexpr auto lambert_serie_utility(T r)
    {
      using elt_t = element_type_t<T>;
      if constexpr( sizeof(elt_t) == 8 )
      {
        using A12 = kumi::result::fill_t<12, elt_t>;
        // clang-format off
        constexpr A12 P =
        {
          -1.0, 2.331643981597124203364, -1.812187885639363490240, 1.936631114492359755363
        , -2.353551201881614516822, 3.066858901050631912893, -4.175335600258177138855
        , 5.858023729874774148815, -8.401032217523977370984, 12.250753501314460424
        , -18.100697012472442755, 27.029044799010561650
        };
        // clang-format on
        return reverse_horner(r, coefficients(P));
      }
      else
      {
        return fam(mone(as(r)), r, eve::horner(r, -1.80949529206e+00f, 2.33164314895e+00f));
      }
    }

    template<typename T, callable_options O>
    constexpr  kumi::tuple<T, T> lambert_(EVE_REQUIRES(cpu_), O const&, T x)
    {
      auto halley = [](auto px, auto w_i, auto max_iters)
        {
          auto w = w_i;
          for( int i = 0; i < max_iters; i++ )
          {
            T e = eve::exp(w);
            T p = inc(w);
            T t = fms(w, e, px);
            t /= if_else(is_gtz(w), e * p, e * p - T(0.5) * inc(p) * t / p);
            w -= t;
            T tol = 10 * eps(as(px)) * eve::max(eve::abs(w), rec[pedantic](eve::abs(p) * e));
            if( eve::all(eve::abs(t) < tol) ) break;
          }
          return w;
        };

      T    q              = x + T(0.367879441171442);
      auto lambert0_small = [](auto pq) { // branch 0 q <= 1.0e-3
        return lambert_serie_utility(eve::sqrt(pq));
      };

      auto lambert0_other = [&halley](auto px, auto pq){ // branch 0 q <= 1.0e'3
        auto p  = eve::sqrt(T(5.436563656918090) * pq);
        auto w1 = dec(p * (inc(p * fam(T(-1.0 / 3), p, T(1.0 / 72)))));
        auto w2 = log(px);
        w2 -= if_else(px > 3, log(w2), zero);
        auto init = if_else(px < one(as(px)), w1, w2);
        return halley(px, init, 10);
      };

      auto lambert1 = [&halley](auto xx, auto qq, auto positivex){ // branch 1 qq > 0
        T    r    = -eve::sqrt(qq);
        auto test = (xx < T(-1.0e-6));
        T    w1(0);
        if( eve::any(test) ) w1 = lambert_serie_utility(r);
        if( eve::all(test) && eve::all(qq < T(3.0e-3)) ) return w1;
        T l1 = log(-xx);
        T l2 = log(-l1);
        T w2 = l1 - l2 + l2 / l1;
        return if_else(is_eqz(xx) && !positivex, minf(as(xx)), halley(xx, w2, 30));
      };

      auto r       = nan(as<T>());                // nan case treated here
      r            = if_else(is_eqz(x), zero, r); // zero case treated here
      r            = if_else(x == inf(as(x)), x, r);
      auto notdone = is_nlez(q) && (q != inf(as(x)));

      if( eve::any(notdone) )
      {
        notdone = next_interval(lambert0_small, notdone, q < T(1.0e-3), r, q);
        if( eve::any(notdone) ) { notdone = last_interval(lambert0_other, q >= T(1.0e-3), r, x, q); }
      }
      auto positivex = is_positive(x);
      if( eve::all(positivex) ) return eve::zip(r, r);
      auto r1 = if_else(positivex, r, lambert1(x, q, positivex));
      return eve::zip(r, r1);
    }
  }
}
