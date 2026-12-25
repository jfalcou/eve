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

#include <iosfwd>

EVE_NAMESPACE
{
  struct default_tolerance
  {
    template<typename C, typename Ct>
    friend auto& operator<<(std::basic_ostream<C, Ct>& os, default_tolerance const&) { return os << "3 * eps"; }
  };

  // ===============================================================================================
  //almost

  template<typename Value>
  struct almost_value
  {
    template<typename T> constexpr auto value(as<T>) const noexcept
    {
      using type = element_type_t<T>;
      if constexpr(std::same_as<Value,default_tolerance>) return 3 * eps(as<type>{});
      else if constexpr(integral_value<Value>)            return value_;
      else                                                return type{value_};
    }

    template<typename C, typename Ct>
    friend auto& operator<<(std::basic_ostream<C, Ct>& os, almost_value const& v)
    {
      return os << v.value_;
    }

    Value value_;
  };

  template<typename Value>
  struct almost_t : rbr::option<almost_t<default_tolerance>, almost_value<Value>>
  {
    using rbr_keyword   = void;
    using keyword_type  = almost_t<default_tolerance>;
    using base_type     = rbr::option<keyword_type, almost_value<Value>>;
    using id_type       = almost_mode;
    static constexpr bool is_flag = false;

    constexpr almost_t() = default;
    constexpr explicit almost_t(Value v) : base_type(almost_value<Value>{v}) {}

    template<eve::scalar_value Type>
    constexpr auto operator=(Type v) const noexcept { return almost_t<Type>{v}; }

    template<typename T>
    constexpr auto operator=(almost_t<T> const& v) const noexcept
    {
      return v;
    }

    template<typename OS, typename V> static void display(OS& os, V const& v)
    {
      os << "almost by " << v;
    }
  };

  inline constexpr almost_t<default_tolerance> almost = {};

  //  ============================================================================================
  // definitely

  template<typename Value>
  struct definitely_value
  {
    template<typename T> constexpr auto value(as<T>) const
    {
      using type = element_type_t<T>;
      if constexpr(std::same_as<Value,default_tolerance>) return 3 * eps(as<type>{});
      else if constexpr(integral_value<Value>)            return value_;
      else                                                return type{value_};
    }

    template<typename C, typename Ct>
    friend auto& operator<<(std::basic_ostream<C, Ct>& os, definitely_value const& v)
    {
      return os << v.value_;
    }

    Value value_;
  };

  template<typename Value>
  struct definitely_t : rbr::option<definitely_t<default_tolerance>, definitely_value<Value>>
  {
    using rbr_keyword   = void;
    using keyword_type  = definitely_t<default_tolerance>;
    using base_type     = rbr::option<keyword_type, definitely_value<Value>>;
    using id_type       = definitely_mode;
    static constexpr bool is_flag = false;

    constexpr definitely_t() = default;
    constexpr explicit definitely_t(Value v) : base_type(definitely_value<Value>{v}) {}

    template<eve::scalar_value Type>
    constexpr auto operator=(Type v) const noexcept { return definitely_t<Type>{v}; }

    template<typename T>
    constexpr auto operator=(definitely_t<T> const& v) const noexcept
    {
      return v;
    }

    template<typename OS, typename V> static void display(OS& os, V const& v)
    {
      os << "definitely by " << v;
    }
  };

  inline constexpr definitely_t<default_tolerance> definitely = {};


  //  ============================================================================================
  // threshold

  template<typename Value>
  struct threshold_value
  {
    template<typename T> constexpr auto value(T const&) const
    {
      using type = element_type_t<T>;
      if constexpr(std::same_as<Value,default_tolerance>) return eps(as<type>{});
      else                                                return type{value_};
    }

    template<typename C, typename Ct>
    friend auto& operator<<(std::basic_ostream<C, Ct>& os, threshold_value const& v)
    {
      return os << v.value_;
    }

    Value value_;
  };

  template<typename Value>
  struct threshold_t : rbr::option<threshold_t<default_tolerance>, threshold_value<Value>>
  {
    using rbr_keyword   = void;
    using keyword_type  = threshold_t<default_tolerance>;
    using base_type     = rbr::option<keyword_type, threshold_value<Value>>;
    using id_type       = threshold_mode;
    static constexpr bool is_flag = false;

    constexpr threshold_t() = default;
    constexpr explicit threshold_t(Value v) : base_type(threshold_value<Value>{v}) {}

    template<eve::scalar_value Type>
    constexpr auto operator=(Type v) const noexcept { return threshold_t<Type>{v}; }

    template<typename T>
    constexpr auto operator=(threshold_t<T> const& v) const noexcept
    {
      return v;
    }

    template<typename OS, typename V> static void display(OS& os, V const& v)
    {
      os << "threshold by " << v;
    }
  };

  inline constexpr threshold_t<default_tolerance> threshold = {};

}
