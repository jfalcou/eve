//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/traits/as_wide.hpp>
#include <eve/traits/as_floating_point.hpp>
#include <eve/traits/as_integer.hpp>
#include <eve/traits/element_type.hpp>
#include <eve/module/core/decorator/core.hpp>

#include <concepts>
#include <type_traits>

EVE_NAMESPACE
{
  namespace _
  {
    // Element-level down/up variable traits. These mirror the former consteval `down`/`up`
    // helpers: they select the next smaller/larger element type (if any) for a scalar
    // element type. The public aliases lift the element out of a wide / logical through
    // `element_type_t` and re-widen the result with `as_wide_as_t`, so these traits are
    // only ever instantiated on scalar types.

    // down: the next smaller type.
    //
    //   - float  -> float16_t, double -> float
    //   - 1-byte types and floats of at most 4 bytes stay unchanged
    //   - larger integrals halve their size, keeping their sign
    //   - anything else (long double, ...) stays unchanged
    //
    // The primary is the identity, and each override is a constrained specialization.
    // The `sizeof(...) > 1` guard sends 1-byte integrals (char, int8_t, bool, ...)
    // back to the primary instead of halving them.
    template<typename T>
    extern T down;

    template<typename T> requires std::same_as<T, float>
    extern eve::float16_t down<T>;

    template<typename T> requires std::same_as<T, double>
    extern float down<T>;

    template<std::signed_integral T> requires (sizeof(T) > 1)
    extern make_integer_t<sizeof(T) / 2, signed> down<T>;

    template<std::unsigned_integral T> requires (sizeof(T) > 1)
    extern make_integer_t<sizeof(T) / 2, unsigned> down<T>;

    // up: the next larger type.
    //
    //   - float -> double, float16_t -> float
    //   - arithmetic types of at least 8 bytes stay unchanged
    //   - smaller integrals double their size, keeping their sign
    //     (bool counts as unsigned here: std::unsigned_integral<bool> is true)
    //   - anything else (long double, ...) stays unchanged
    //
    // The `sizeof(...) < 8` guard sends int64_t / uint64_t / double back to the
    // primary instead of doubling them.
    template<typename T>
    extern T up;

    template<typename T> requires std::same_as<T, float>
    extern double up<T>;

    template<typename T> requires std::same_as<T, float16_t>
    extern float up<T>;

    template<std::signed_integral T> requires (sizeof(T) < 8)
    extern make_integer_t<sizeof(T) * 2, signed> up<T>;

    template<std::unsigned_integral T> requires (sizeof(T) < 8)
    extern make_integer_t<sizeof(T) * 2, unsigned> up<T>;
  }

  template <value T> using downgrade_t = eve::as_wide_as_t<decltype(_::down<eve::element_type_t<T>>), T>;
  template <value T> using upgrade_t   = eve::as_wide_as_t<decltype(  _::up<eve::element_type_t<T>>), T>;

  template <value T> downgrade_t<T> downgrade(T const & a){return convert(a, as<element_type_t<downgrade_t<T>>>()); }
  template <value T>   upgrade_t<T>   upgrade(T const & a){return convert(a, as<element_type_t<upgrade_t  <T>>>()); }

  namespace _
  {
    // Lazy upgrade under an option set: `upgrade_if_t<Options, T>` is `upgrade_t<T>` when
    // `Options` contains the [widen] flag, `T` otherwise. The specialization is only
    // selected for values, so `upgrade_t<T>` is never formed for non-value `T`.
    template<typename O, typename T, bool = value<T> && O::contains(eve::widen)>
    struct upgrade_if_impl
    {
      using type = T;
    };

    template<typename O, typename T>
    struct upgrade_if_impl<O, T, true>
    {
      using type = upgrade_t<T>;
    };
  }

  template<typename O, typename T> using upgrade_if_t = typename _::upgrade_if_impl<O, T>::type;

  namespace _
  {
    // Split an element into two of the next smaller type, doubling the width.
    // Elements that are already the smallest of their kind keep the input unchanged.
    template<typename T>
    extern T split_down;

    template<simd_value T>
    requires (sizeof(element_type_t<T>) != (integral_value<T> ? 1 : 2))
    extern eve::wide<downgrade_t<element_type_t<T>>, width_v<T> * 2> split_down<T>;
  }

  template <typename T>
  using split_down_t = decltype(_::split_down<T>);
}
