//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/traits/as_logical.hpp>
#include <eve/utility/overload.hpp>
#include <eve/module/core/decorator/core.hpp>

EVE_NAMESPACE
{
template<typename Options>
struct true_t : constant_callable<true_t, Options, lower_option, upper_option>
{
  template<typename T>
  EVE_ABI static constexpr auto value(eve::as<T> const&, auto const&)
  {
    return as_logical_t<T>(true);
  }

  template<typename T>
  EVE_ABI constexpr as_logical_t<T>  operator()(as<T> const& v) const { return EVE_DISPATCH_CALL(v); }

  EVE_CALLABLE_OBJECT(true_t, true__);
};

//================================================================================================
//! @addtogroup eve_core_constants
//! @{
//!   @var true_
//!   @brief Computes the logical true_ value.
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
//!     template<typename T> constexpr eve::as_logical_t<T> true_(as<T> x);
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x` :  [Type wrapper](@ref eve::as) instance embedding the type of the constant.
//!
//!    **Return value**
//!
//!      The call `eve::true_(as<T>())` returns [elementwise](@ref glossary_elementwise), the true
//!      logical value.
//!
//!  @groupheader{Example}
//!
//!  @godbolt{doc/core/constant/true_.cpp}
//!
//================================================================================================
inline constexpr auto true_ = functor<true_t>;
//================================================================================================
//! @}
//================================================================================================
}
