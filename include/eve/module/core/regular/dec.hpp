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
#include <eve/module/core/constant/one.hpp>
#include <eve/module/core/constant/maxrepint.hpp>
#include <eve/module/core/regular/sub.hpp>
#include <eve/module/core/regular/is_eqz.hpp>
#include <eve/module/core/regular/all.hpp>
#include <eve/module/core/regular/convert.hpp>
#include <eve/module/core/detail/modular.hpp>
#include <eve/traits/apply_fp16.hpp>

EVE_NAMESPACE
{
  template<typename Options>
  struct dec_t : elementwise_callable<dec_t, Options, saturated_option, lower_option,
                                      upper_option, strict_option, mod_option>
  {
    template<eve::value T>
    EVE_ABI constexpr T operator()(T v) const
    {
      using O = decltype(this->options());
      if constexpr (O::contains(mod))
      {
        static_assert(!(O::contains(saturated) || O::contains(lower) || O::contains(upper)),
                      "[eve::dec] The mod option cannot be combined with saturated, lower or upper");

        [[maybe_unused]] auto modulus = this->options()[mod].value(as(v));

        EVE_ASSERT((modulus > 0) && (modulus <= maxrepint(as(modulus))), "[eve::dec] Modulus value out of range");
        EVE_ASSERT(eve::all((v >= 0) && (v < modulus)),
                  "[eve::dec] Input values must be in the range [0, modulus[ when using the mod option");
      }

      return EVE_DISPATCH_CALL(v);
    }

    EVE_CALLABLE_OBJECT(dec_t, dec_);
  };

//================================================================================================
//! @addtogroup eve_core_arithmetic
//! @{
//!   @var dec
//!   @brief `elementwise_callable` object returning the input decremented by 1.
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
//!      // Regular overload
//!      constexpr auto dec(value auto x)                          noexcept; // 1
//!
//!      // Lanes masking
//!      constexpr auto dec[conditional_expr auto c](value auto x) noexcept; // 2
//!      constexpr auto dec[logical_value auto m](value auto x)    noexcept; // 2
//!
//!      // Semantic options
//!      constexpr auto dec[saturated](value auto x)               noexcept; // 3
//!      constexpr auto dec[lower](value auto x)                   noexcept; // 4
//!      constexpr auto dec[upper](value auto x)                   noexcept; // 5
//!      constexpr auto dec[lower][strict](value auto x)           noexcept; // 4
//!      constexpr auto dec[upper][strict](value auto x)           noexcept; // 5
//!      constexpr auto dec[mod = p](value auto x)                 noexcept; // 6
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x`: [SIMD or scalar value](@ref eve::value).
//!     * `c`: [Conditional expression](@ref eve::conditional_expr) masking the operation.
//!     * `m`: [Logical value](@ref eve::logical_value) masking the operation.
//!     * `p`: modulo p operation. p must be flint less than maxflint.
//!
//!    **Return value**
//!
//!      1. The value of `x - 1` is returned.
//!      2. [The operation is performed conditionally](@ref conditional).
//!      3. The saturated decrementation of `x`. More specifically, for signed integral,
//!         `dec[saturated](valmin(as<T>{}))` returns `eve::valmin(as<T>{}))`. This has no effect on floating types.
//!      4. The decrement is computed in a 'round toward \f$-\infty\f$ mode. The result is guaranteed
//!         to be less or equal to the exact one (except for Nans). Combined with `strict` the option
//!       ensures generally faster computation, but strict inequality. This has no effect on integral types.
//!      5. The decrement is computed  in a 'round toward \f$\infty\f$ mode. The result is guaranteed
//!         to be greater or equal to the exact one (except for Nans).Combined with `strict` the option
//!       ensures generally faster computation, but strict inequality. This has no effect on integral types.
//!      6. Computes the result in modular arithmetic. the parameter must be flint positive
//!        and less than the modulus. The modulus itself must be positive and less than maxflint. The result of the
//!        operation is unspecified if these conditions are not met.
//!
//!  @groupheader{Example}
//!  @godbolt{doc/core/dec.cpp}
//================================================================================================
  inline constexpr auto dec = functor<dec_t>;
//================================================================================================
//! @}
//================================================================================================

  namespace _
  {
    template<value T, callable_options O>
    constexpr auto dec_(EVE_REQUIRES(emulated_), O const& o, T v) noexcept
      requires(_::fp16_should_apply<T>)
    {
      if constexpr (O::contains(upper) || O::contains(lower)) return _::map(dec[o], v);
      else                                                    return apply_fp16_as_fp32(dec[o], v);
    }

    template<value T, callable_options O>
    constexpr T dec_(EVE_REQUIRES(cpu_), O const& o, T const& a) noexcept
    {
      if constexpr (O::contains(mod))
      {
        auto p = o[mod].value(as(a));
        return eve::if_else(eve::is_eqz(a), eve::dec(p), eve::dec(a));
      }
      if constexpr(integral_value<T> && O::contains(saturated))
      {
        return dec[a != valmin(eve::as(a))](a);
      }
      else if constexpr( signed_integral_scalar_value<T>)
      {
        using u_t = as_integer_t<T>;
        return T(u_t(a)+u_t(-1));
      }
      else return sub[o](a, one(eve::as(a)));
    }

    template<conditional_expr C, value T, callable_options O>
    constexpr T dec_(EVE_REQUIRES(cpu_), C cond, O const& o, T const& a) noexcept
    {
      if constexpr(simd_value<T>)
      {
        using           m_t = as_logical_t<T>;
        constexpr bool  iwl = T::abi_type::is_wide_logical;

        if constexpr (O::contains(mod))
        {
          auto p = o[mod].value(as(a));
          auto alt = alternative(cond, a, as<T>{});
          return if_else(cond, if_else(a == 0, p - 1, dec(a)), alt);
        }
        else if constexpr(integral_value<T> && O::contains(saturated))
        {
          if constexpr (C::has_alternative)
          {
            return if_else(cond, dec[a != valmin(eve::as(a))](a), alternative(cond, a, as<T>{}));
          }
          else
          {
            return dec[cond.mask(as<m_t>{}) && (a != valmin(eve::as(a)))](a);
          }
        }
        else if constexpr(integral_value<T> && iwl)
        {
          using e_t = element_type_t<T>;
          constexpr bool scalar_cond = []
          {
            if constexpr( relative_conditional_expr<C> ) return false;
            else return scalar_value<decltype(std::declval<C>().mask(as<e_t>{}))>;
          }();

          if constexpr( scalar_cond )
          {
            auto m = cond.mask(as<std::uint8_t>{});
            auto d = bit_cast(m.mask(), as<std::int8_t>{});

            if constexpr (C::has_alternative) return if_else(m, a + d, alternative(cond, a, as(a)));
            else                              return a + d;
          }
          else
          {
            auto m = cond.mask(as<m_t>{});
            auto d = convert(m.bits(), as_element<T>{});

            if constexpr (C::has_alternative) return if_else(m, a + d, alternative(cond, a, as(a)));
            else                              return a + d;
          }
        }
        else                                       return sub[o][cond](a, one(eve::as(a)));
      }
      else                                         return sub[o][cond](a, one(eve::as(a)));
    }
  }
}
