//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/implementation.hpp>
#include <eve/detail/skeleton.hpp>
#include <eve/concept/value.hpp>
#include <eve/traits/comparisons.hpp>
#include <eve/traits/as_logical.hpp>
#include <eve/module/core/constant/eps.hpp>
#include <eve/module/core/regular/abs.hpp>
#include <eve/module/core/regular/convert.hpp>
#include <eve/module/core/regular/dist.hpp>
#include <eve/module/core/regular/is_not_nan.hpp>
#include <eve/module/core/regular/max.hpp>
#include <eve/module/core/regular/nb_values.hpp>
#include <eve/module/core/decorator/tolerance.hpp>

EVE_NAMESPACE::_
{
  template<value T, callable_options O>
   constexpr as_logical_t<T>
  is_not_equal_(EVE_REQUIRES(cpu_), O const&, logical<T> a, logical<T> b) noexcept
  {
    if constexpr (scalar_value<T>) return as_logical_t<T>(a != b);
    else                           return bit_cast(is_not_equal(a.bits(), b.bits()), as(a));
  }

  template<value T, callable_options O>
   constexpr as_logical_t<T>
  is_not_equal_(EVE_REQUIRES(cpu_), O const & o, T const& a, T const& b) noexcept
  {
    if constexpr( eve::product_type<element_type_t<T>> )
    {
      static_assert(_::supports_equality_v<T> == _::supports_inequality_v<T>,
        "Either both or none of eve::comparisons::equal and eve::comparisons::not_equal must be provided");
      if constexpr (has_equality_support<T>) return comparisons<T>::not_equal(a,b);
      else                                   return a.storage() != b.storage();
    }
    else if constexpr (O::contains(definitely))
    {
      using w_t = as_logical_t<T>;

      auto tol = o[definitely].value(as(a));

      if constexpr (integral_value<decltype(tol)>)
        return if_else(nb_values(a, b) > tol, true_(as<w_t>()), false_(as<w_t>())) ;
      else
        return dist[pedantic](a, b) > tol * max(eve::abs(a), eve::abs(b));
    }
    else if constexpr (O::contains(numeric))
    {
      auto tmp  = is_not_equal(a, b);
      if constexpr (floating_value<T>) return tmp && (is_not_nan(a) || is_not_nan(b));
      else                             return tmp;
    }
    else
    {
      if constexpr(scalar_value<T>) return as_logical_t<T>(a != b);
      else                          return apply_over( []<typename E>(E const& e, E const& f)
                                                        { return as_logical_t<E>(e != f); }
                                                      , a, b
                                                      );
    }
  }
}
