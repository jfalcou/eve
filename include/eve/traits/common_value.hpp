//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/concept/simd.hpp>
#include <eve/detail/concepts.hpp>
#include <eve/traits/as_wide.hpp>
#include <eve/traits/as_logical.hpp>
#include <eve/traits/as_arithmetic.hpp>
#include <eve/traits/width.hpp>
#include <type_traits>

EVE_NAMESPACE::_
{
  //================================================================================================
  //================================================================================================
  template<typename T, typename U>
  extern undefined common_value_step;

  template<plain_scalar_value T, plain_scalar_value U>
  extern decltype(std::declval<T>() + std::declval<U>()) common_value_step<T, U>;

  template<scalar_value T, arithmetic_simd_value U>
  extern U common_value_step<T, U>;

  template<arithmetic_simd_value T, scalar_value U>
  extern T common_value_step<T, U>;

  template<arithmetic_simd_value T>
  extern T common_value_step<T, T>;

  template<typename T, typename U>
  using common_value_step_t = decltype(common_value_step<T, U>);

  template<bool Long, typename... Ts>
  extern undefined common_value_fold;

  template<typename T>
  extern T common_value_fold<false, T>;

  template<typename... Ts>
  requires( sizeof...(Ts) == 0 )
  extern undefined common_value_fold<false, void, Ts...>;

  template<typename R, typename... Args>
  extern undefined common_value_fold<false, R(Args...)>;

  template<typename... Ts>
  using common_value_fold_t = decltype(common_value_fold<(sizeof...(Ts) > 8), Ts...>);

  template<typename T, typename U, typename... Ts>
  extern common_value_step_t<T, common_value_fold_t<U, Ts...>> common_value_fold<false, T, U, Ts...>;

  template< typename T0, typename T1, typename T2, typename T3
          , typename T4, typename T5, typename T6, typename T7
          , typename U, typename... Ts
          >
  extern common_value_step_t<T0, common_value_step_t<T1, common_value_step_t<T2, common_value_step_t<T3,
         common_value_step_t<T4, common_value_step_t<T5, common_value_step_t<T6, common_value_step_t<T7,
         common_value_fold_t<U, Ts...>>>>>>>>>
  common_value_fold<true, T0, T1, T2, T3, T4, T5, T6, T7, U, Ts...>;

  template<typename... Ts>
  extern undefined common_value_type;

  template<typename T0, typename... Ts>
  requires( !scalar_value<T0> || ... || !scalar_value<Ts> )
  extern common_value_fold_t<T0, Ts...> common_value_type<T0, Ts...>;

  template<scalar_value T0, scalar_value... Ts>
  requires( all_the_same<T0, Ts...> )
  extern T0 common_value_type<T0, Ts...>;

  template<typename... Ts>
  concept has_common_value = !std::same_as<decltype(common_value_type<Ts...>), undefined>;
}

EVE_NAMESPACE
{
  /// Computes the SIMD-compatible common type between all `Ts`.
  template<typename... Ts>
  requires( _::has_common_value<Ts...> )
  using common_value_t = std::remove_cvref_t<decltype(_::common_value_type<Ts...>)>;

  template<typename... Ts>
  struct common_value {};

  template<typename... Ts>
  requires( _::has_common_value<Ts...> )
  struct common_value<Ts...> { using type = common_value_t<Ts...>; };
}

EVE_NAMESPACE::_
{
  //================================================================================================
  //================================================================================================
  template<typename EA, typename EB>
  inline constexpr bool common_logical_prefers_first =
      (sizeof(EA) < sizeof(EB))
  ||  (   sizeof(EA) == sizeof(EB)
      && (   (!signed_value<EA> && signed_value<EB>)
          || (   signed_value<EA> == signed_value<EB>
              && (   (integral_value<EA> && !integral_value<EB>)
                  || (integral_value<EA> == integral_value<EB> && std::same_as<decltype(EA{} + EB{}), EA>)
                 )
             )
         )
      );

  template<typename A, typename B>
  extern B common_logical_tie;

  template<typename A, typename B>
  requires( common_logical_prefers_first< as_arithmetic_t<element_type_t<A>>
                                        , as_arithmetic_t<element_type_t<B>>
                                        > )
  extern A common_logical_tie<A, B>;

  template<typename T, typename U>
  extern undefined common_logical_step;

  template<typename T>
  extern T common_logical_step<T, T>;

  template<typename U>
  requires( !std::same_as<U, bool> )
  extern U common_logical_step<bool, U>;

  template<typename T>
  requires( !std::same_as<T, bool> )
  extern T common_logical_step<T, bool>;

  template<simd_value T, simd_value U>
  requires( !std::same_as<T, U> )
  extern decltype(common_logical_tie<T, U>) common_logical_step<T, U>;

  template<simd_value T, scalar_value U>
  extern T common_logical_step<T, U>;

  template<scalar_value T, simd_value U>
  extern U common_logical_step<T, U>;

  template<scalar_value T, scalar_value U>
  requires( !std::same_as<T, U> )
  extern decltype(common_logical_tie<T, U>) common_logical_step<T, U>;

  template<typename T, typename U>
  using common_logical_step_t = decltype(common_logical_step<T, U>);

  template<bool Long, typename... Ts>
  extern undefined common_logical_fold;

  template<typename T>
  extern T common_logical_fold<false, T>;

  template<typename... Ts>
  requires( sizeof...(Ts) == 0 )
  extern undefined common_logical_fold<false, void, Ts...>;

  template<typename... Ts>
  using common_logical_fold_t = decltype(common_logical_fold<(sizeof...(Ts) > 8), Ts...>);

  template<typename T, typename U, typename... Ts>
  extern common_logical_step_t<T, common_logical_fold_t<U, Ts...>> common_logical_fold<false, T, U, Ts...>;

  template< typename T0, typename T1, typename T2, typename T3
          , typename T4, typename T5, typename T6, typename T7
          , typename U, typename... Ts
          >
  extern common_logical_step_t<T0, common_logical_step_t<T1, common_logical_step_t<T2, common_logical_step_t<T3,
         common_logical_step_t<T4, common_logical_step_t<T5, common_logical_step_t<T6, common_logical_step_t<T7,
         common_logical_fold_t<U, Ts...>>>>>>>>>
  common_logical_fold<true, T0, T1, T2, T3, T4, T5, T6, T7, U, Ts...>;

  template<typename... Ts>
  extern undefined common_logical_type;

  template<typename T0, typename... Ts>
  extern common_logical_fold_t<as_logical_t<T0>, as_logical_t<Ts>...> common_logical_type<T0, Ts...>;

  template<typename... Ts>
  concept has_common_logical = !std::same_as<decltype(common_logical_type<Ts...>), undefined>;
}

EVE_NAMESPACE
{
  template<typename... Ts>
  requires( _::has_common_logical<Ts...> )
  using common_logical_t = std::remove_cvref_t<decltype(_::common_logical_type<Ts...>)>;

  template<typename... Ts>
  struct common_logical {};

  template<typename... Ts>
  requires( _::has_common_logical<Ts...> )
  struct common_logical<Ts...> { using type = common_logical_t<Ts...>; };
}
