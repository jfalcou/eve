//======================================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//======================================================================================================================
#pragma once

#include <eve/utility/as_element.hpp>
#include <eve/arch/abi.hpp>
#include <eve/detail/concepts.hpp>
#include <eve/utility/overload/impl/strict_elementwise.hpp>

EVE_NAMESPACE::_
{
  template<typename Target>
  struct local_converter_t
  {
    constexpr auto operator()(auto e) const
    {
      if constexpr (scalar_value<decltype(e)>) return static_cast<Target>(e);
      else                                     return e;
    }
  };

  template<typename Target>
  inline constexpr local_converter_t<Target>  local_converter = {};
}

EVE_NAMESPACE
{
  //====================================================================================================================
  //! @addtogroup eve_extensions
  //! @{
  //!   @struct elementwise_callable
  //!   @brief CRTP base class giving an EVE's @callable the elementwise function semantic
  //!
  //!   **Defined in Header**
  //!
  //!   @code
  //!   #include <eve/utility/overload.hpp>
  //!   @endcode
  //!
  //!   Elementwise functions in EVE are built using a very common pattern. Inheriting from eve::elementwise_callable
  //!   simplifies the implementation of such @callable by just requiring the definition of the architecture specific
  //!   implementations functions.
  //!
  //!   Elementwise functions in EVE automatically supports masking, aggregated and emulated cases.
  //!   Elementwise @callable are also able to handle mixed SIMD/Scalar calls by performing all the required
  //!   conversions, letting the implementation of the deferred overload named in the EVE_CALLABLE_OBJECT to only
  //!   handle common type cases.
  //!
  //!   @tparam Func          Type of current @callable being implemented.
  //!   @tparam OptionsValues Type of stored options.
  //!   @tparam Options       List of supported option specifications.
  //!
  //!   @see strict_elementwise_callable
  //! @}
  //====================================================================================================================
  template< template<typename> class Func
          , typename OptionsValues
          , typename... Options
          >
  struct elementwise_callable : strict_elementwise_callable<Func, OptionsValues, Options...>
  {
    using base_t = strict_elementwise_callable<Func, OptionsValues, Options...>;
    using func_t = typename base_t::func_t;

    template<typename Src, typename Tgt>
    EVE_ABI static constexpr Tgt cvt(Src e, as<Tgt>)
    {
      if      constexpr (std::same_as<Src, Tgt>)                       return e;
      else if constexpr (std::same_as<Src, bool> || scalar_value<Src>) return Tgt{e};
      else                                                             return _::call_convert(e, as_element<Tgt>{});
    }

    template<callable_options O, typename T, typename... Ts>
    EVE_ABI constexpr auto adapt_call(auto arch, O const& opts, T x, Ts... xs) const
    {
      // we test for no logicals first to prevent mishandling bools
      constexpr bool no_logicals = !(eve::logical_value<T> || ... || eve::logical_value<Ts>);
      constexpr bool all_bools   = (std::same_as<T, bool> && ... && std::same_as<Ts, bool>);

      if constexpr (all_bools)
      {
        constexpr bool has_implementation = requires{ func_t::deferred_call(arch, opts, x, xs...); };
        if constexpr(has_implementation) return func_t::deferred_call(arch, opts, x, xs...);
        else
        {
          static_assert ( has_implementation
                        , "[EVE] - Implementation for current logical callable cannot be called or is ambiguous"
                        );
          return _::ignore{};
        }
      }
      else if constexpr (no_logicals)
      {
        using cv_t  = common_value_t<T, Ts...>;
        using cve_t = element_type_t<cv_t>;
        constexpr _::local_converter_t<cve_t> s_cvt{};

        constexpr bool is_callable = !std::same_as< _::ignore
                                                  , decltype(base_t::adapt_call(arch, opts, s_cvt(x), s_cvt(xs)...))
                                                  >;

        if constexpr (is_callable)     return base_t::adapt_call(arch, opts, s_cvt(x), s_cvt(xs)...);
        else
        {
          constexpr bool is_convertible = requires{ func_t::deferred_call(arch, opts, cv_t{x}, cv_t{xs}...); };

          if constexpr(is_convertible) return func_t::deferred_call(arch, opts, cv_t{x}, cv_t{xs}...);
          else                         return _::ignore{};
        }
      }
      else
      {
        using          cl_t         = common_logical_t<T, Ts...>;
        constexpr bool any_emulated = (emulated_abi<T> || ... || emulated_abi<Ts>);

        if constexpr(any_emulated)  return base_t::behavior(arch, opts, cvt(x, as<cl_t>{}), cvt(xs, as<cl_t>{})...);
        else
        {
          constexpr bool is_callable = !std::same_as<_::ignore, decltype(base_t::adapt_call(arch, opts, x, xs...))>;

          if constexpr(is_callable) return base_t::behavior(arch, opts, x, xs...);
          else                      return base_t::behavior(arch, opts, cvt(x, as<cl_t>{}), cvt(xs, as<cl_t>{})...);
        }
      }
    }

    template<callable_options O, typename T, typename... Ts>
    EVE_ABI constexpr auto behavior(auto arch, O const& opts, T x0, Ts... xs) const
    {
      if constexpr (match_option<condition_key, O, ignore_none_>)
      {
        constexpr bool supports_call = !std::same_as<_::ignore, decltype(adapt_call(arch,opts,x0,xs...))>;
        static_assert(supports_call, "[EVE] - Implementation for current elementwise callable cannot be called or is ambiguous");
        return adapt_call(arch, opts, x0, xs...);
      }
      else
      {
        return base_t::behavior(arch, opts, x0, xs...);
      }
    }
  };
}
