//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/deps/kumi.hpp>
#include <eve/as.hpp>
#include <eve/concept/compatible.hpp>
#include <eve/concept/vectorized.hpp>
#include <eve/traits/element_type.hpp>
#include <eve/traits/as_wide.hpp>
#include <type_traits>

//==================================================================================================
//! @defgroup eve_struct Structured Types Management
//! @brief Traits and functions to handle user defined types in SIMD registers
//!
//! **EVE** provides various elements to simplify the management of user-defined structures
//! as vectorized types.
//!
//! **Convenience header:** @code{.cpp} #include <eve/traits/product_type.hpp> @endcode
//==================================================================================================

EVE_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_struct
  //! @{
  //================================================================================================

  //================================================================================================
  //! @brief  Register a user-defined type to supports ordering
  //!
  //! @tparam Type  Type to register as supporting ordering operators
  //!
  //! **Required header:** `#include <eve/traits/product_type.hpp>`
  //!
  //! By default, instances of `eve::wide<T>` where `T` is an User-Defined Product Type supports
  //! ordering. However, one can specialize `eve::supports_ordering` for a given type to evaluates
  //! to `false` in order to disable ordering for this type.
  //!
  //! Alternatively, any type `T` providing an internal `eve_disable_ordering` type will be
  //! treated as if `eve::supports_ordering<T>::``value` evaluates to `false`, thus disabling
  //! ordering operators for `eve::wide<T>`.
  //!
  //! ### Helper variable template
  //!
  //! @code
  //! template<typename Type>
  //! inline constexpr bool supports_ordering_v = eve::supports_ordering<Type>::value;
  //! @endcode
  //================================================================================================
  template<typename Type> struct supports_ordering : std::true_type
  {};

  template<typename Type>
  requires requires(Type t) { typename Type::eve_disable_ordering; }
  struct supports_ordering<Type> : std::false_type
  {};

  template<typename Type>
  inline constexpr bool supports_ordering_v = supports_ordering<Type>::value;

  //================================================================================================
  //! @brief Opt-in traits for eve::like concept compliance
  //!
  //! **Required header:** `#include <eve/traits/product_type.hpp>`
  //!
  //! `eve::supports_like` is meant ot be specialized to indicates that `Wrapper` models
  //! `eve::like<Wrapper,T>`.
  //!
  //! @tparam Wrapper Type to adapt for the eve::like concept
  //! @tparam Self    Type to
  //================================================================================================
  template<typename Wrapper, typename Self> struct supports_like : std::false_type {};

  template <typename Wrapper, typename Self>
  requires requires(Wrapper) { typename Wrapper::is_like; }
  struct supports_like<Wrapper, Self> :
  std::bool_constant<std::same_as<Self, typename std::remove_cvref_t<Wrapper>::is_like>>
  {};

  //================================================================================================
  //! @brief Specifies semantic compatibility between wrapper/wrapped types
  //!
  //! **Required header:** `#include <eve/traits/product_type.hpp>`
  //!
  //! `eve::like<Wrapper, T>` is a concept that indicates that a wrapper type provides most of the
  //! functionality of another type `T`. By definition `T` always models `eve::like<T>`.
  //!
  //! A `Wrapper` models `like< Wrapper, T>` if it either defines an internal type `is_like` that
  //! evaluates to `T` or `eve::supports_like<Wrapper,T>` is specialized to evaluates to `T`.
  //!
  //! @groupheader{Examples}
  //!  - `eve::wide<T>` models `eve::like<eve::wide<T>,T>`
  //================================================================================================
  template<typename Wrapper, typename Self>
  concept like = std::same_as<std::remove_cvref_t<Wrapper>, Self> ||
                 supports_like<std::remove_cvref_t<Wrapper>, Self>::value;

  //================================================================================================
  //! @brief Customization point for product type construction
  //!
  //! **Required header:** `#include <eve/traits/product_type.hpp>`
  //!
  //! A product type whose parts satisfy an invariant specializes `eve::product_type_builder`, so
  //! that `eve::wide<Type, N>(parts...)` enforces the invariant in every lane.
  //!
  //! If `Type` is a [eve::product_type](@ref kumi::concepts::product_type),
  //! `eve::wide<Type, N>::storage_type` is a `kumi::tuple` with a register `eve::wide<T, N>` for
  //! each part of type `T` in `Type`. `eve::wide<Type, N>(parts...)` builds this storage by calling
  //! `product_type_builder<Type>::make(eve::as<Storage>{}, parts...)`.
  //!
  //! @tparam Type  Product type of the elements of the register
  //!
  //! @groupheader{Special Cases}
  //!
  //! Only `eve::wide<Type, N>(parts...)` calls `make`:
  //!   - The generator-based constructor, the splat constructor, the constructors from lanes,
  //!     `set`, and the assignment of a value of `Type` write each lane from a value of `Type`.
  //!   - The default constructor leaves the parts indeterminate when `Type` is trivially default
  //!     constructible, and splats `Type{}` otherwise.
  //!   - [Shuffles](@ref eve_core_named_shuffles), `eve::wide::slice`, `eve::if_else`, and the
  //!     constructor that combines smaller registers copy lanes of their arguments.
  //!   - The constructor from an `eve::soa_ptr`, the constructor and the assignment from a
  //!     `storage_type`, and the writes of a part through `get<I>` on the register, as in the
  //!     [compound operators](@ref eve::struct_support) of `Type`, store the parts unchanged.
  //!
  //! None of these paths enforces the invariant. A lane satisfies it only if the value or the
  //! parts copied into that lane already satisfy it.
  //!
  //! @groupheader{Examples}
  //!
  //! @godbolt{doc/traits/product_type_builder.cpp}
  //================================================================================================
  template<typename Type> struct product_type_builder
  {
    //! @brief Returns the parts given, completed by a register of `T{}` for each missing part of
    //!        type `T`
    //!
    //! With fewer values than `Type` has parts, the values go to the first parts, in order.
    //!
    //! @tparam Storage `storage_type` of `eve::wide<Type, N>`
    //! @param  parts   Values passed for the parts of `Type`, each converted to the register of its
    //!                 part
    //! @return A value of type `Storage`
    template<typename Storage, typename... Parts>
    EVE_ABI static constexpr auto make(as<Storage>, Parts const&...parts) noexcept
    {
      constexpr auto given   = sizeof...(Parts);
      auto           missing = kumi::generate<kumi::size_v<Storage> - given>(
          []<std::size_t I>(kumi::index_t<I>)
          { return kumi::element_t<given + I, Storage>(kumi::element_t<given + I, Type> {}); });

      return kumi::cat(kumi::tuple {parts...}, missing);
    }
  };

  //================================================================================================
  //! @brief CRTP base-class to declare operators for user-defined product type
  //!
  //! **Required header:** `#include <eve/traits/product_type.hpp>`
  //!
  //! `eve::struct_support` is a CRTP based helper class to define product type like user-defined
  //! type. If `Self` is this type that inherits from `eve::struct_supports<Self,Fields...>`, it will
  //! behave as a structure containing members of type `Fields...` and provides supports for
  //! operators based on the implementation of `Self`.
  //!
  //! Generated operators include:
  //!   - Member-wise equality is provided by default
  //!   - Lexicographial order is provided unless `eve::supports_ordering<Self>::value` evaluates to `false`
  //!   - Binary operators are provided if the corresponding compound assignment operator is provided.
  //!     E.g `operator+` will be generated if `Self::operator+=` is defined. Note that no operators
  //!     is generated by combining existing operator (like operator-= b from operator+= and operator-)
  //!     to maximize optimization opportunities.
  //!
  //! `eve::struct_support` also automatically generates the data member for `Self` that are
  //!  stored within a `kumi::tuple` and accessible via `get<N>(*this)`.
  //!
  //! @tparam Self    Type to use as CRTP derived class
  //! @tparam Fields  Variadic list describing the data member of `Self`
  //!
  //! @groupheader{Examples}
  //!
  //! @godbolt{doc/traits/struct_support.cpp}
  //================================================================================================
  template <typename Self, typename... Fields>
  struct struct_support;

  namespace _
  {
    std::false_type derived_from_struct_support_impl(...);

    template <typename Self, typename ... Fields>
    std::true_type derived_from_struct_support_impl(struct_support<Self, Fields...> const&);

    template <typename Type>
    concept derived_from_struct_support = decltype(derived_from_struct_support_impl(std::declval<Type>()))::value;
  }

  template <typename Self, typename ... Fields>
  struct struct_support : kumi::tuple<Fields...>
  {
    using tuple_type = kumi::tuple<Fields...>;

    template<like<Self> Z1, like<Self> Z2>
    EVE_ABI friend auto operator+(Z1 x, Z2 y) requires requires { x += x; }
    {
      // Check which one is actually the product_type
      if constexpr(product_type<element_type_t<Z1>>)
      {
        as_wide_as_t<Z1,Z2> that(x);
        return that += y;
      }
      else
      {
        return y + x;
      }
    }

    template<like<Self> Z1, like<Self> Z2>
    EVE_ABI friend auto operator-(Z1 x, Z2 y) requires requires { x -= x; }
    {
      // Check which one is actually the product_type
      if constexpr(product_type<element_type_t<Z1>>)
      {
        as_wide_as_t<Z1,Z2> that(x);
        return that -= y;
      }
      else
      {
        as_wide_as_t<Z2,Z1> that(x);
        return that -= y;
      }
    }

    template<like<Self> Z1, like<Self> Z2>
    EVE_ABI friend auto operator*(Z1 x, Z2 y) requires requires { x *= x; }
    {
      // Check which one is actually the product_type
      if constexpr(product_type<element_type_t<Z1>>)
      {
        as_wide_as_t<Z1,Z2> that(x);
        return that *= y;
      }
      else
      {
        return y * x;
      }
    }

    template<like<Self> Z1, like<Self> Z2>
    EVE_ABI friend auto operator/(Z1 x, Z2 y)
    requires requires { x /= x; }
    {
      // Check which one is actually the product_type
      if constexpr(product_type<element_type_t<Z1>>)
      {
        as_wide_as_t<Z1,Z2> that(x);
        return that /= y;
      }
      else
      {
        as_wide_as_t<Z2,Z1> that(x);
        return that /= y;
      }
    }

    template<like<Self> Z1, like<Self> Z2>
    EVE_ABI friend auto operator%(Z1 x, Z2 y)
    requires requires { x %= x; }
    {
      // Check which one is actually the product_type
      if constexpr(product_type<element_type_t<Z1>>)
      {
        as_wide_as_t<Z1,Z2> that(x);
        return that %= y;
      }
      else
      {
        as_wide_as_t<Z2,Z1> that(x);
        return that %= y;
      }
    }

    template<like<Self> Z1, like<Self> Z2>
    EVE_ABI friend auto operator^(Z1 x, Z2 y)
    requires requires { x ^= x; }
    {
      // Check which one is actually the product_type
      if constexpr(product_type<element_type_t<Z1>>)
      {
        as_wide_as_t<Z1,Z2> that(x);
        return that ^= y;
      }
      else
      {
        as_wide_as_t<Z2,Z1> that(x);
        return that ^= y;
      }
    }

    template<like<Self> Z1, like<Self> Z2>
    EVE_ABI friend auto operator&(Z1 x, Z2 y)
    requires requires { x &= x; }
    {
      // Check which one is actually the product_type
      if constexpr(product_type<element_type_t<Z1>>)
      {
        as_wide_as_t<Z1,Z2> that(x);
        return that &= y;
      }
      else
      {
        as_wide_as_t<Z2,Z1> that(x);
        return that &= y;
      }
    }

    template<like<Self> Z1, like<Self> Z2>
    EVE_ABI friend auto operator|(Z1 x, Z2 y)
    requires requires { x |= x; }
    {
      // Check which one is actually the product_type
      if constexpr(product_type<element_type_t<Z1>>)
      {
        as_wide_as_t<Z1,Z2> that(x);
        return that |= y;
      }
      else
      {
        as_wide_as_t<Z2,Z1> that(x);
        return that |= y;
      }
    }

    template<like<Self> Z1, integral_value Z2>
    EVE_ABI friend auto operator<<(Z1 x, Z2 y)
    requires requires { x <<= y; }
    {
      x <<= y;
      return x;
    }

    template<like<Self> Z1, integral_value Z2>
    EVE_ABI friend auto operator>>(Z1 x, Z2 y)
    requires requires { x >>= y; }
    {
      x >>= y;
      return x;
    }

    friend auto operator< (eve::like<Self> auto x, eve::like<Self> auto y) requires (!supports_ordering_v<Self>) = delete;
    friend auto operator<=(eve::like<Self> auto x, eve::like<Self> auto y) requires (!supports_ordering_v<Self>) = delete;
    friend auto operator> (eve::like<Self> auto x, eve::like<Self> auto y) requires (!supports_ordering_v<Self>) = delete;
    friend auto operator>=(eve::like<Self> auto x, eve::like<Self> auto y) requires (!supports_ordering_v<Self>) = delete;
  };
  //================================================================================================
  //! @}
  //================================================================================================
}

template <eve::_::derived_from_struct_support Type>
struct std::tuple_size<Type> : std::tuple_size<typename Type::tuple_type> {};

template <std::size_t I, eve::_::derived_from_struct_support Type>
struct std::tuple_element<I, Type> : std::tuple_element<I, typename Type::tuple_type> {};
