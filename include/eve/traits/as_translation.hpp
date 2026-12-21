//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/translation.hpp>
#include <eve/deps/kumi.hpp>
#include <eve/detail/wide_forward.hpp>
#include <eve/memory/pointer.hpp>
#include <eve/traits/value_type.hpp>
#include <eve/traits/pointer.hpp>

#include <bit>
#include <new>

EVE_NAMESPACE
{
  //================================================================================================
  //! @brief Translates a value to its translated type.
  //!
  //! @param val The value to translate
  //! @return The translated value of type `translate_t<V>`
  //================================================================================================
  template <typename V>
  constexpr translate_t<V> translate(V const& val)
  {
    if constexpr (has_plain_translation<element_type_t<V>>) return std::bit_cast<translate_t<V>>(val);
    else                                                    return val;
  }

  //================================================================================================
  //! @brief Translates an `std::array` to an `std::array` of its translated value type and the same size.
  //!
  //! @tparam T The element type of the array to translate
  //! @tparam N The size of the array to translate
  //! @param  val The array to translate
  //! @return The translated array of type `std::array<translate_t<T>, N>`
  //================================================================================================
  template <typename T, size_t N>
  constexpr std::array<translate_t<T>, N> translate(std::array<T, N> val)
  {
    if constexpr (has_plain_translation<element_type_t<T>>) return std::bit_cast<std::array<translate_t<T>, N>>(val);
    else                                                    return val;
  }

  //================================================================================================
  //! @brief Translates a mutable reference to a reference its translated type.
  //!
  //! @param val The mutable reference to translate
  //! @return A mutable reference to the translated representation of `val`
  //================================================================================================
  template <typename V>
  constexpr translate_t<V>& translate_ref(V& val)
  {
    return reinterpret_cast<translate_t<V>&>(val);
  }

  //================================================================================================
  //! @brief Translates an `as` type wrapper to a type wrapper of its translated type.
  //!
  //! @tparam V The wrapper type to translate
  //! @return Type tag for the translated type
  //!
  //! @code
  //!   enum class E: int { };
  //!   eve::as<E> tag;
  //!   static_assert(std::same_as<decltype(eve::translate(tag)), eve::as<int>>);
  //! @endcode
  //================================================================================================
  template <typename V>
  constexpr auto translate(as<V>)
  {
    return as<translate_t<V>>{};
  }

  //================================================================================================
  //! @brief Translates a pointer to get a pointer to the same value through its translated type.
  //!
  //! @param ptr The pointer to translate
  //! @return A pointer of the translated type
  //!
  //! @code
  //!   enum class E: int { };
  //!   E* ptr;
  //!   static_assert(std::same_as<decltype(eve::translate_ptr(ptr)), int*>);
  //! @endcode
  //================================================================================================
  template <_::scalar_pointer Ptr>
  constexpr auto translate_ptr(Ptr ptr)
  {
    if constexpr (has_plain_translation<value_type_t<Ptr>>)
    {
      using trans_t = _::copy_qualifiers_t<translated_value_type_t<Ptr>, Ptr>;

      if constexpr (std::is_pointer_v<Ptr>)
      {
        return std::launder(reinterpret_cast<trans_t*>(ptr));
      }
      else
      {
        return std::bit_cast<typename Ptr::template rebind<trans_t>>(ptr);
      }
    }
    else
    {
      return ptr;
    }
  }

  //================================================================================================
  //! @var translate_into
  //! @brief Translates a value to another type that is part of the same translation tree.
  //!
  //! @code
  //!   translate_into(Src val, as<Dst>)                                 -> Dst                   // (1)
  //!   translate_into(kumi::tuple<Src...> val, as<kumi::tuple<Dst...>>) -> kumi::tuple<Dst...>   // (2)
  //!   translate_into(kumi::array<Src, N> val, as<kumi::array<Dst, N>>) -> kumi::array<Dst, N>   // (3)
  //! @endcode
  //!
  //!   1. Translates a single value.
  //!   2. Translates a tuple, member by member.
  //!   3. Translates an array, element by element.
  //!
  //! @code
  //!   enum class A : int { };
  //!   enum class B : int { };
  //!   A a;
  //!   B b = eve::translate_into(a, eve::as<B>{});
  //! @endcode
  //================================================================================================
  struct translate_into_t
  {
    template <typename Dst, translatable_into<Dst> Src>
    constexpr Dst operator()(Src const& val, as<Dst>) const
    {
      return std::bit_cast<Dst>(val);
    }

    template <typename... Dst, typename... Src>
    requires (sizeof...(Dst) == sizeof...(Src))
    constexpr kumi::tuple<Dst...> operator()(kumi::tuple<Src...> const& val, as<kumi::tuple<Dst...>>) const
    {
      return kumi::map(*this, val, kumi::tuple{as<Dst>{}...});
    }

    template <typename Dst, typename Src, std::size_t N>
    constexpr kumi::array<Dst, N> operator()(kumi::array<Src, N> const& val, as<kumi::array<Dst, N>>) const
    {
      return kumi::map(*this, val, kumi::fill<N>(as<Dst>{}));
    }
  } inline constexpr translate_into;
}
