//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/traits.hpp>
#include <eve/traits/as_floating_point.hpp>

#include <concepts>
#include <type_traits>

EVE_NAMESPACE::_
{
  template<typename T, bool HasSIMD>
  concept compatible_candidate = (HasSIMD && simd_value<T>) || (!HasSIMD && value<T>);

  template<bool HasSIMD, typename... Ts>
  extern undefined first_candidate;

  template<bool HasSIMD, typename... Ts>
  using first_candidate_t = decltype(first_candidate<HasSIMD, Ts...>);

  template<bool HasSIMD, typename T, typename... Ts>
  extern first_candidate_t<HasSIMD, Ts...> first_candidate<HasSIMD, T, Ts...>;

  template<bool HasSIMD, compatible_candidate<HasSIMD> T, typename... Ts>
  extern T first_candidate<HasSIMD, T, Ts...>;

  template< bool HasSIMD
          , typename T0, typename T1, typename T2, typename T3
          , typename T4, typename T5, typename T6, typename T7
          , typename... Ts
          >
  requires( !(  compatible_candidate<T0, HasSIMD> || compatible_candidate<T1, HasSIMD>
            ||  compatible_candidate<T2, HasSIMD> || compatible_candidate<T3, HasSIMD>
            ||  compatible_candidate<T4, HasSIMD> || compatible_candidate<T5, HasSIMD>
            ||  compatible_candidate<T6, HasSIMD> || compatible_candidate<T7, HasSIMD>
             )
          )
  extern first_candidate_t<HasSIMD, Ts...> first_candidate<HasSIMD, T0, T1, T2, T3, T4, T5, T6, T7, Ts...>;

  template<typename... Ts>
  inline constexpr bool any_simd_v = (simd_value<Ts> || ...);

  template<bool HasSIMD, typename Candidate, typename... Ts>
  inline constexpr bool all_compatible_v =
      ((!compatible_candidate<Ts, HasSIMD> || std::same_as<Ts, Candidate>) && ...);

  template<typename... Ts>
  using compatible_type = first_candidate_t<any_simd_v<Ts...>, Ts...>;

  template<typename...> extern std::type_identity<undefined> common_compatible;

  template<typename T>
  extern std::type_identity<T> common_compatible<T>;

  template<typename T0, typename T1, typename... Ts>
  requires( all_compatible_v<any_simd_v<T0, T1, Ts...>, compatible_type<T0, T1, Ts...>, T0, T1, Ts...> )
  extern std::type_identity<compatible_type<T0, T1, Ts...>> common_compatible<T0, T1, Ts...>;

  template<typename... Ts>
  using common_compatible_type = typename decltype(common_compatible<Ts...>)::type;
}

EVE_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_traits
  //! @{
  //!
  //! @typedef common_compatible_t
  //!
  //! @brief Computes the type compatible with a list of [values](@ref eve::value)
  //!
  //! **Required header:** `#include <eve/traits/common_compatible.hpp>`
  //!
  //! If all `Ts...` are all identical to a given `T` and model eve::value, provides the
  //! type `T`.
  //!
  //! If `Ts...` contains a set of types modeling eve::scalar_value and a set of types modeling
  //! eve::simd_value all identical to a given `T`, provides the type `T`.
  //!
  //! Otherwise, common_compatible_t<Ts...> does not name a type (substitution failure).
  //!
  //! @tparam Ts Variadic list of types to process
  //!
  //! #### Helper types
  //!
  //! @code{.cpp}
  //! template<typename Ts...>
  //! using common_compatible_t = decltype(_::common_compatible<Ts...>);
  //! @endcode
  //!
  //! <br/>
  //! #### Example
  //!
  //! [**See it live on Compiler Explorer**](https://godbolt.org/z/h8eePWxn3)
  //!
  //! @include{lineno} doc/traits/common_compatible.cpp
  //!
  //! @}
  //================================================================================================
  template<typename... Ts>
  requires( !std::same_as<_::common_compatible_type<Ts...>, _::undefined> )
  using common_compatible_t = _::common_compatible_type<Ts...>;

  template < typename... Ts> using common_compatible_floating_t =
    as_floating_point_t<common_compatible_t<Ts...>>;

  template < typename... Ts> using common_compatible_floating_elt_t =
    element_type_t<common_compatible_floating_t<Ts...>>;
}
