//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/config.hpp>

#include <compare>
#include <optional>
#include <type_traits>

EVE_NAMESPACE::_
{
  using nullopt_t = std::nullopt_t;
  inline constexpr nullopt_t nullopt = std::nullopt;

  template<typename T>
  requires std::is_trivially_copyable_v<T> && std::is_default_constructible_v<T>
  struct optional
  {
    using value_type = T;

    constexpr optional() = default;
    constexpr optional(nullopt_t) {}
    constexpr optional(T v) : engaged(true), val(v) {}

    constexpr explicit operator bool() const { return engaged; }
    constexpr bool     has_value() const { return engaged; }

    constexpr T&       value() { return val; }
    constexpr T const& value() const { return val; }
    constexpr T        value_or(T v) const { return engaged ? val : v; }

    constexpr T&       operator*() { return val; }
    constexpr T const& operator*() const { return val; }
    constexpr T*       operator->() { return &val; }
    constexpr T const* operator->() const { return &val; }

    constexpr bool operator==(optional const&) const  = default;
    constexpr auto operator<=>(optional const&) const = default;

    bool engaged = false;
    T    val     = {};
  };
}
