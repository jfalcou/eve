//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <concepts>
#include <type_traits>

#include <eve/concept/value.hpp>
#include <eve/deps/kumi.hpp>

EVE_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_traits
  //! @{
  //!
  //! @struct common_type
  //!
  //! @brief Computes a type that can represent all values in a list of types.
  //!
  //! **Required header:** `#include <eve/traits/common_type.hpp>`
  //!
  //! Similar to `std::common_type`.
  //!
  //! We cannot use `std::common_type` because it tends to return a bigger type:
  //!   For example: `std::int16_t`, `std::int8_t` will return `std::int32_t`: https://godbolt.org/z/vjf9c45E5
  //!
  //! We also do not follow standard promotion rules:
  //!      `std::common_type_t<std::int16_t, std::uint16_t>` is `std::int32_t`
  //! BUT: `std::common_type_t<std::int32_t, std::uint32_t>` is `std::uint32_t`
  //! We always do like 32 bit one: - `eve::common_type_t<std::int16_t, std::uint16_t>` is `std::uint16_t`
  //!
  //! For functors from eve/constant support is incomplete: FIX-#941.
  //! For now, we just skip them.
  //!
  //! *NOTE:* for signed unsigned of the same size we return unsigned of this size (same as std).
  //!
  //! For product types TODO: FIX-#905
  //! Right now we have some simplified logic.
  //!
  //! @}
  //================================================================================================
  template<typename... Ts>
  struct common_type;

  template<typename... Ts>
  using common_type_t = typename common_type<Ts...>::type;

  // We don't care for not default constructible types.
  template<typename... Ts>
  concept have_common_type = requires(Ts...) { { typename common_type<Ts...>::type{} }; };
}

EVE_NAMESPACE::_
{
  template<typename T>
  concept common_type_arithmetic = std::is_arithmetic_v<T> || std::same_as<T, eve::float16_t>;

  template<typename T, typename U>
  extern std::type_identity<undefined> common_type_step;

  template<typename T, typename U>
  using common_type_step_t = typename decltype(common_type_step<T, U>)::type;

  namespace common_type_fold_ns
  {
    template<typename T> struct tag { using type = T; };

    template<typename T, typename U>
    tag<common_type_step_t<T, U>> operator%(tag<T>, tag<U>);
  }

  template<bool Long, typename... Ts>
  extern std::type_identity<undefined> common_type_fold;

  template<typename T>
  extern std::type_identity<T> common_type_fold<false, T>;

  template<typename... Ts>
  using common_type_fold_t = typename decltype(common_type_fold<(sizeof...(Ts) > 3), Ts...>)::type;

  template<typename T, typename U, typename... Ts>
  extern std::type_identity<common_type_fold_t<common_type_step_t<T, U>, Ts...>> common_type_fold<false, T, U, Ts...>;

  // From four types on, a fold expression over a declared-only operator keeps the cost linear in the
  // number of types: recursing on the remaining types would name all of them at every step.
  // The fold lives in an alias that receives the whole pack: MSVC drops the last type when the fold
  // is written in the specialisation itself, and g++ rejects the alias if part of the pack is named.
  template<typename... Ts>
  using common_type_fold_expr = typename decltype( ( ... % common_type_fold_ns::tag<Ts>{} ) )::type;

  template<typename... Ts>
  extern std::type_identity<common_type_fold_expr<Ts...>> common_type_fold<true, Ts...>;

  //================================================================================================
  template<typename T, typename U>
  inline constexpr bool common_arithmetic_keeps_first =
      (floating_scalar_value<T> && !floating_scalar_value<U>)
  ||  (sizeof(T) == sizeof(U) && !floating_scalar_value<U> && !std::unsigned_integral<U>);

  template<typename T, typename U>
  extern U common_arithmetic;

  template<typename T, typename U>
  requires( sizeof(U) < sizeof(T) )
  extern decltype(common_arithmetic<U, T>) common_arithmetic<T, U>;

  template<typename T, typename U>
  requires( sizeof(T) <= sizeof(U) && common_arithmetic_keeps_first<T, U> )
  extern T common_arithmetic<T, U>;

  //================================================================================================
  template<typename A, typename B>
  extern undefined common_tuple;

  template<typename... Ts, typename... Us>
  requires( sizeof...(Ts) == sizeof...(Us)
        && (!std::same_as<common_type_fold_t<Ts, Us>, undefined> && ...)
          )
  extern kumi::tuple<common_type_fold_t<Ts, Us>...> common_tuple<kumi::tuple<Ts...>, kumi::tuple<Us...>>;

  template<bool PickT, bool PickU, typename T, typename U, typename R>
  extern R common_product_pick;

  template<bool PickU, typename T, typename U, typename R>
  extern T common_product_pick<true, PickU, T, U, R>;

  template<typename T, typename U, typename R>
  extern U common_product_pick<false, true, T, U, R>;

  template< typename T, typename U
          , typename TF = kumi::result::flatten_all_t<T>, typename UF = kumi::result::flatten_all_t<U>
          , typename F  = decltype(common_tuple<TF, UF>)
          >
  extern decltype(common_product_pick
                  < std::same_as<F, TF> && (!is_kumi_tuple<T>::value || !(std::same_as<F, UF> && !is_kumi_tuple<U>::value))
                  , std::same_as<F, UF>
                  , T, U, F
                  >) common_flat_product;

  template<typename T, typename U, typename TF, typename UF>
  extern undefined common_flat_product<T, U, TF, UF, undefined>;

  template< typename T, typename U
          , typename TT = kumi::as_tuple_t<T>, typename UT = kumi::as_tuple_t<U>
          , typename R  = decltype(common_tuple<TT, UT>)
          >
  extern decltype(common_product_pick
                  < std::same_as<R, TT> && !is_kumi_tuple<T>::value
                  , std::same_as<R, UT> && !is_kumi_tuple<U>::value
                  , T, U, R
                  >) common_product;

  template<typename T, typename U, typename TT, typename UT>
  extern decltype(common_flat_product<T, U>) common_product<T, U, TT, UT, undefined>;

  //================================================================================================
  template<typename T>
  extern std::type_identity<T> common_type_step<T, T>;

  template<typename U>
  requires( !std::same_as<U, undefined> )
  extern std::type_identity<undefined> common_type_step<undefined, U>;

  template<common_type_arithmetic T, common_type_arithmetic U>
  requires( !std::same_as<T, U> )
  extern std::type_identity<decltype(common_arithmetic<T, U>)> common_type_step<T, U>;

  template<typename T, typename U>
  requires( !std::same_as<T, U> && !(common_type_arithmetic<T> && common_type_arithmetic<U>) && !value<T> )
  extern std::type_identity<U> common_type_step<T, U>;

  template<typename T, typename U>
  requires( !std::same_as<T, U> && !(common_type_arithmetic<T> && common_type_arithmetic<U>)
         && value<T> && !value<U>
          )
  extern std::type_identity<T> common_type_step<T, U>;

  template<typename T, typename U>
  requires( !std::same_as<T, U> && !(common_type_arithmetic<T> && common_type_arithmetic<U>)
         && value<T> && value<U> && product_type<T> && product_type<U>
          )
  extern std::type_identity<decltype(common_product<T, U>)> common_type_step<T, U>;
}

EVE_NAMESPACE
{
  template<typename... Ts>
  struct common_type {};

  template<typename T, typename... Ts>
  requires( !std::same_as<_::common_type_fold_t<T, Ts...>, _::undefined> )
  struct common_type<T, Ts...>
  {
    using type = _::common_type_fold_t<T, Ts...>;
  };
}
