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
  struct one_t : constant_callable<one_t, Options, lower_option, upper_option>
  {
    template<typename T>
    EVE_ABI static constexpr T value(eve::as<T> const&, auto const&)
    {
      if constexpr(std::same_as<T, eve::float16_t>) return _::float16_from_bits(0x3C00);
      else                                       return T(1);
    }

    template<plain_value T>
    EVE_ABI constexpr T operator()(as<T> const& v) const { return EVE_DISPATCH_CALL(v); }

    EVE_CALLABLE_OBJECT(one_t, one_);
  };

//================================================================================================
//! @addtogroup eve_core_constants
//! @{
//!   @var one
//!   @brief Computes the constant \f$1\f$.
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
//!     template<eve::plain_value T> constexpr T one(as<T> x) noexcept;
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x` :  [Type wrapper](@ref eve::as) instance embedding the type of the constant.
//!
//!    **Return value**
//!
//!      The call `eve::one(as<T>())` is semantically equivalent to `T(1)`
//!
//!  @groupheader{Example}
//!
//!  @godbolt{doc/core/constant/one.cpp}
//!
//================================================================================================
inline constexpr auto one = functor<one_t>;

// Required for if_else optimisation detections
using callable_one_ = tag_t<one>;
//================================================================================================
//! @}
//================================================================================================
}
