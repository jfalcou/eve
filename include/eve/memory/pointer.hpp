//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/memory/aligned_ptr.hpp>
#include <eve/deps/kumi.hpp>
#include <eve/concept/range.hpp>

#include <algorithm>
#include <concepts>

EVE_NAMESPACE
{
  template<typename T> struct pointer_traits {};

  template<typename T> struct pointer_traits<T*>        { using value_type = T; };
  template<typename T> struct pointer_traits<T const*>  { using value_type = T; };

  template<typename T>
  requires (!_::range<T> && requires { typename T::value_type; })
  struct pointer_traits<T>
  {
    using value_type = typename T::value_type;
  };

  template<typename... Ptrs>
  struct pointer_traits<kumi::tuple<Ptrs...>>
  {
    using value_type = kumi::tuple<typename pointer_traits<Ptrs>::value_type...>;
  };
}

EVE_NAMESPACE::_
{

  template<typename Ptr>
  concept data_source = requires(Ptr p)
  {
    typename pointer_traits<Ptr>::value_type;
  };

  template<typename T>
  inline constexpr bool is_aligned_ptr_v = false;

  template<typename Type, std::ptrdiff_t Lanes>
  inline constexpr bool is_aligned_ptr_v<aligned_ptr<Type, Lanes>> = true;

  template <typename Ptr>
  concept scalar_pointer = std::is_pointer_v<Ptr> || is_aligned_ptr_v<Ptr>;

  template<typename T, typename Ptr> struct dereference_as;

  template<typename T, typename Ptr>
  requires( !eve::product_type<Ptr> )
  struct dereference_as<T,Ptr>
  {
    using base = typename pointer_traits<Ptr>::value_type;
    static constexpr bool value = std::same_as<T,base>;
  };

  template<typename T, typename... Ptrs>
  struct dereference_as<T, kumi::tuple<Ptrs...>>
  {
    using base = kumi::tuple<typename pointer_traits<Ptrs>::value_type...>;
    static constexpr bool value = std::same_as<T,base>;
  };

  template <typename U, typename T, std::ptrdiff_t Lanes>
  auto ptr_cast(eve::aligned_ptr<T, Lanes> p)
  {
    return aligned_ptr<U, Lanes * sizeof(T) / sizeof(U)>{(U*)(p.get())};
  }

  template <typename U, typename T>
  auto ptr_cast(T* p)
  {
    return (U*)p;
  }

  template<typename T, width_type L, width_type Lanes>
  auto reduce_alignment(aligned_ptr<T, L> p, lanes_t<Lanes>) noexcept
  {
    return aligned_ptr<T, std::min(L, Lanes)> {p};
  }

  template<typename T, width_type Lanes>
  T* reduce_alignment(T* p, lanes_t<Lanes>) noexcept
  {
    return p;
  }
}
