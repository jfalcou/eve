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

EVE_NAMESPACE::_
{
  template<typename T,int S,int V> struct cmn
  {
    using type = T;
    static constexpr bool is_valid = (V==1) || (V==0 && S==1);
  };

    template<typename A, typename B, int S1, int V1, int S2, int V2>
    constexpr auto operator%(cmn<A,S1,V1>, cmn<B,S2,V2>)
    {
      constexpr bool sa = scalar_value<A> , sb  = scalar_value<B>;
      constexpr bool va = simd_value<A>   , vb  = simd_value<B>;
      constexpr int mxs = std::max(S1,S2) , mxv = std::max(V1,V2);

            if constexpr(std::same_as<A,B>) return cmn<A,mxs  ,mxv  >{};
      else  if constexpr(va && vb)          return cmn<A,mxs  ,mxv+1>{};
      else  if constexpr(sa && sb)          return cmn<A,mxs+1,mxv  >{};
      else  if constexpr(va && sb)          return cmn<A,mxs  ,mxv  >{};
      else  if constexpr(sa && vb)          return cmn<B,mxs  ,mxv  >{};
      else  if constexpr(value<A>)          return cmn<A,S1,V1>{};
      else                                  return cmn<B,S2,V2>{};
    }

  template<typename T>
  using cmn_t = _::cmn<T, scalar_value<T>, simd_value<T>>;

  template<typename... Ts>
  using compact_t = decltype((cmn_t<Ts>{} % ...));

  template<typename... Ts>
  inline constexpr bool is_common_compatible_pack_v = compact_t<Ts...>::is_valid;
}

EVE_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_traits
  //! @{
  //!
  //! @var common_compatible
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
  //! Otherwise, the program is ill-formed.
  //!
  //! @tparam Ts Variadic list of types to process
  //!
  //! #### Helper types
  //!
  //! @code{.cpp}
  //! template<typename Ts...>
  //! using common_compatible_t = decltype(common_compatible<Ts...>);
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
  template<typename... Ts> extern _::undefined<Ts...> common_compatible;

  template<typename T>
  extern T common_compatible<T>;

  template<typename T0, typename... Ts>
  requires ( _::is_common_compatible_pack_v<T0, Ts...>)
  extern typename _::compact_t<T0, Ts...>::type common_compatible<T0,Ts...>;

  template<typename... Ts>
  using common_compatible_t = decltype(common_compatible<Ts...>);

  template < typename... Ts> using common_compatible_floating_t =
    as_floating_point_t<common_compatible_t<Ts...>>;

  template < typename... Ts> using common_compatible_floating_elt_t =
    element_type_t<common_compatible_floating_t<Ts...>>;
}
