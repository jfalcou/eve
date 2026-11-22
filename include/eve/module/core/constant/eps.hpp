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
  struct eps_t : constant_callable<eps_t, Options, lower_option, upper_option>
  {
    template<typename T>
    EVE_ABI static constexpr T value(eve::as<T> const&, auto const&)
    {
      if      constexpr(std::integral<T>        ) return T(1);
      else if constexpr(std::same_as<T, eve::float16_t>) return T(0x1p-10);
      else if constexpr(std::same_as<T, float>  ) return T(0x1p-23);
      else if constexpr(std::same_as<T, double> ) return T(0x1p-52);
    }

    template<plain_value T>
    EVE_ABI constexpr T operator()(as<T> const& v) const { return EVE_DISPATCH_CALL(v); }

    EVE_CALLABLE_OBJECT(eps_t, eps_);
  };

//================================================================================================
//! @addtogroup eve_core_constants
//! @{
//!   @var eps
//!   @brief Computes a constant to the machine epsilon.
//!
//!   **Defined in Header**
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
//!     template<eve::plain_value T> constexpr T eps(as<T> x) noexcept;
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x` :  [Type wrapper](@ref eve::as) instance embedding the type of the constant.
//!
//!   **Return value**
//!
//!   The call `eve::eps(as<T>())` returns [elementwise](@ref glossary_elementwise) the difference
//!   between 1 and the least value greater than 1 of the type.
//!
//!   * If T is an [integral value](@ref eve::integral_value) the elements returned are equal to one.
//!   * If T is a  [floating value](@ref eve::floating_value) the elements returned are equal to:
//!     * 1.1920929e-07f        if the [elements type](@ref eve::element_type) is `float`.
//!     * 2.220446049250313e-16 if the [elements type](@ref eve::element_type) is `double`.
//!
//!   @groupheader{Example}
//!
//!   @godbolt{doc/core/constant/eps.cpp}
//!
//================================================================================================
  inline constexpr auto eps = functor<eps_t>;
//================================================================================================
//! @}
//================================================================================================
}
