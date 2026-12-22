//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/constant/eps.hpp>
#include <eve/module/core/decorator/core.hpp>
#include <eve/module/core/constant/one.hpp>

#include <iosfwd>

EVE_NAMESPACE
{
  //  ============================================================================================
  // mod

   struct default_mod
  {
    template<typename C, typename Ct>
    friend auto& operator<<(std::basic_ostream<C, Ct>& os, default_mod const&) { return os << "1"; }
  };

  template<typename Value>
  struct mod_value
  {
    template<typename T> constexpr element_type_t<T> value(as<T>) const noexcept
    {
      using type = element_type_t<T>;
      if constexpr(std::same_as<Value,default_mod>) return eve::one(as<type>{});
      else                                          return type(value_);
    }

    template<typename C, typename Ct>
    friend auto& operator<<(std::basic_ostream<C, Ct>& os, mod_value const& v)
    {
      return os << v.value_;
    }

    Value value_;
  };

  template<typename Value>
  struct mod_t : rbr::option<mod_t<default_mod>, mod_value<Value>>
  {
    using rbr_keyword   = void;
    using keyword_type  = mod_t<default_mod>;
    using base_type     = rbr::option<keyword_type, mod_value<Value>>;
    using id_type       = mod_mode;
    static constexpr bool is_flag = false;

    constexpr mod_t() = default;
    constexpr explicit mod_t(Value v) : base_type(mod_value<Value>{v}) {}

    template<eve::value Type>
    constexpr auto operator=(Type v) const noexcept { return mod_t<Type>{v}; }

    template<typename T>
    constexpr auto operator=(mod_t<T> const& v) const noexcept
    {
      return v;
    }

    template<typename OS, typename V> static void display(OS& os, V const& v)
    {
      os << "mod by " << v;
    }
  };

  inline constexpr mod_t<default_mod> mod = {};

}
