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
struct minlogdenormal_t : constant_callable<minlogdenormal_t, Options, lower_option, upper_option>
{
  template<typename T, typename Opts>
  EVE_ABI static constexpr T value(eve::as<T> const&, Opts const&)
  {
    if constexpr(std::same_as<T, float>)
    {
      return T(-0x1.9fe36ap+6);
    }
    else
    {
      return T(-0x1.74910d52d3052p+9);
    }
  }

  template<floating_value T>
  EVE_ABI constexpr T operator()(as<T> const& v) const { return EVE_DISPATCH_CALL(v); }

  EVE_CALLABLE_OBJECT(minlogdenormal_t, minlogdenormal_);
};

//================================================================================================
//! @addtogroup eve_math_constants
//! @{
//!   @var minlogdenormal
//!   @brief Callable object computing the least value for which eve::exp is denormal and not zero.
//!
//!   **Defined in Header**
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
//!      template< eve::floating_value T >
//!      T minlogdenormal(as<T> x) noexcept;
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x` :  [Type wrapper](@ref eve::as) instance embedding the type of the constant.
//!
//!    **Return value**
//!
//!      The call `eve::minlogdenormal(as<T>())` returns the least value for which eve::exp is denormal and not zero.
//!
//!  @groupheader{Example}
//!
//!  @godbolt{doc/math/minlogdenormal.cpp}
//================================================================================================
inline constexpr auto minlogdenormal = functor<minlogdenormal_t>;
//================================================================================================
//! @}
//================================================================================================
}
