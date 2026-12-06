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

  namespace _
  {
    // Member Detector idiom, https://en.wikibooks.org/wiki/More_C%2B%2B_Idioms/Member_Detector:
    // construct_probe<Type>::construct is ambiguous exactly when Type declares a construct, member
    // templates included, which neither &Type::construct nor void_t can see.
    struct construct_fallback
    { static void construct(); };

    template<typename Type>
    struct construct_probe
        : Type
        , construct_fallback
    {};

    template<typename Type>
    concept declares_construct = std::is_class_v<Type> && !std::is_final_v<Type>
                                 && !requires { &construct_probe<Type>::construct; };
  }

  //================================================================================================
  //! @brief Customization point for product type construction
  //!
  //! **Required header:** `#include <eve/traits/product_type.hpp>`
  //!
  //! `eve::product_type_traits<Type>` enforces the invariant of the product type `Type` in every
  //! lane that `eve::wide<Type, N>(values...)` builds. It uses a specialization of
  //! `eve::product_type_traits<Type>`, or the static member function `Type::construct` if it
  //! exists.
  //!
  //! This constructor turns each value into a register, `eve::wide<T, N>` for a part of type `T`
  //! and a register of `N` lanes past the last part, then stores
  //! `product_type_traits<Type>::construct(eve::as<Storage>{}, parts...)`. It exists only for the
  //! values that `construct` accepts. `Storage` is a `kumi::tuple` of one register per part.
  //!
  //! A `Type::construct` that is a template on `Storage` also builds the parts of a scalar. A
  //! constructor of a type derived from [eve::struct_support](@ref eve::struct_support) calls it
  //! with `eve::as<tuple_type>{}`.
  //!
  //! @tparam Type  Product type of the elements of the register
  //!
  //! @groupheader{Special Cases}
  //!
  //! Only `eve::wide<Type, N>(values...)` calls `construct`. The other constructors, the shuffles,
  //! and the writes of a part copy values, lanes, or parts unchanged, and a lane they write
  //! satisfies the invariant when its source does. A read of a lane copies its parts into a
  //! `Type{}`.
  //!
  //! @groupheader{Examples}
  //!
  //! @godbolt{doc/traits/product_type_traits.cpp}
  //================================================================================================
  template<typename Type> struct product_type_traits
  {
    //! @brief Builds a `Storage` from the parts given, by `Type::construct` when `Type` declares it
    //!
    //! When `Type` declares a member `construct`, `construct` accepts only the values it accepts.
    //! Otherwise `construct` accepts at most as many values as `Type` has parts, and returns the
    //! parts given, completed by a register of `T{}` for each missing part of type `T`. With fewer
    //! values than `Type` has parts, the values go to the first parts, in order.
    //!
    //! @tparam Storage `storage_type` of `eve::wide<Type, N>`
    //! @param  parts   Registers built from the values given to `eve::wide<Type, N>`
    //! @return A value of type `Storage`
    template<typename Storage, typename... Parts>
    EVE_ABI static constexpr auto construct(as<Storage>, Parts const&...parts) noexcept
    requires(requires(Parts const&...ps) { Type::construct(as<Storage> {}, ps...); }
             || (!_::declares_construct<Type> && sizeof...(Parts) <= kumi::size_v<Storage>))
    {
      if constexpr( _::declares_construct<Type> )
      {
        return Type::construct(as<Storage> {}, parts...);
      }
      else
      {
        constexpr auto given   = sizeof...(Parts);
        auto           missing = kumi::generate<kumi::size_v<Storage> - given>(
            []<std::size_t I>(kumi::index_t<I>)
            { return kumi::element_t<given + I, Storage>(kumi::element_t<given + I, Type> {}); });

        return kumi::cat(kumi::tuple {parts...}, missing);
      }
    }
  };

  namespace _
  {
    template<std::size_t I, typename Storage, typename V>
    struct part : as_wide_as<V, kumi::element_t<0, Storage>>
    {};

    template<std::size_t I, typename Storage, typename V>
    requires(I < kumi::size_v<Storage>)
    struct part<I, Storage, V> : kumi::element<I, Storage>
    {};

    template<std::size_t I, typename Storage, typename V>
    using part_t = typename part<I, Storage, V>::type;

    template<typename Type, typename Storage, std::size_t... I, typename... Vs>
    EVE_ABI auto
    construct_from_values(as<Storage>, std::index_sequence<I...>, Vs const&...vs) noexcept
        -> decltype(product_type_traits<Type>::construct(as<Storage> {},
                                                         part_t<I, Storage, Vs>(vs)...))
    {
      return product_type_traits<Type>::construct(as<Storage> {}, part_t<I, Storage, Vs>(vs)...);
    }
  }

  //================================================================================================
  //! @brief Specifies that eve::product_type_traits builds a `Storage` from a list of values
  //!
  //! **Required header:** `#include <eve/traits/product_type.hpp>`
  //!
  //! `eve::product_type_constructible<Type, Storage, Values...>` is satisfied when
  //! `product_type_traits<Type>::construct(eve::as<Storage>{}, parts...)` is well-formed, where
  //! `parts...` are the `Values...` turned into registers by the rules of eve::product_type_traits.
  //! `eve::wide<Type, N>(values...)` requires it, with the `storage_type` of `eve::wide<Type, N>`
  //! as `Storage`.
  //!
  //! @tparam Type    Product type of the elements of the register
  //! @tparam Storage `storage_type` of `eve::wide<Type, N>`
  //! @tparam Values  Types of the values given to `eve::wide<Type, N>`
  //!
  //! @groupheader{Examples}
  //!  - With `s_t` the `storage_type` of `eve::wide<kumi::tuple<int, float>>`,
  //!    `eve::product_type_constructible<kumi::tuple<int, float>, s_t, int>` is satisfied, and
  //!    `eve::product_type_constructible<kumi::tuple<int, float>, s_t, int, float, float>` is not.
  //================================================================================================
  template<typename Type, typename Storage, typename... Values>
  concept product_type_constructible = requires(Values const&...vs) {
    _::construct_from_values<Type>(as<Storage> {}, std::index_sequence_for<Values...> {}, vs...);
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
    //! Type of the `kumi::tuple` base that stores the fields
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
