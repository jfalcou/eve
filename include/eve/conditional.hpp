//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/as.hpp>
#include <eve/assert.hpp>
#include <eve/concept/conditional.hpp>
#include <eve/detail/abi.hpp>
#include <eve/detail/bits.hpp>
#include <eve/detail/function/bit_cast.hpp>
#include <eve/forward.hpp>
#include <eve/traits.hpp>
#include <type_traits>
#include <iosfwd>
#include <compare>

//==================================================================================================
//! @defgroup eve_conditional Conditional Expressions
//! @brief    Types and operations to defines conditional mask expressions
//!
//! Masking lanes from an eve::simd_value is a frequent operations. To simplify and optimize such
//! code, **EVE** provides objects and functions to define conditions with a high-level of
//! flexibility including: alternative value, index-based relative conditions and more.
//!
//! **See also:** @ref conditional
//==================================================================================================
EVE_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_conditional
  //! @{
  //================================================================================================

  //================================================================================================
  //! @brief Conditional/Alternative wrapper
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //! eve::or_ wraps any eve::conditional_expr with an alternative value to be used whenever
  //! the conditional value evaluates to `false`.
  //!
  //! @tparam C Type of the wrapped eve::conditional_expr value
  //! @tparam V Type of the wrapped alternative eve::value
  //================================================================================================
  template<typename C, typename V> struct or_ : C
  {
    static constexpr bool has_alternative = true;

    //! The type of the alternative value.
    using alternative_type = V;

    //! The type of the wrapped conditional expression.
    using conditional_type = C;

    //! Wraps a eve::conditional_expr with an alternative value
    constexpr or_(C const& c, V const& v) : C(c), alternative(v) {}

    //! Returns the underlying, alternative-less conditional expression
    constexpr C base() const { return *this; }

    //! Creates a eve::conditional_expr with a new alternative value
    template<typename T> constexpr auto rebase(T v) const
    {
      return or_<C,T>{static_cast<C const&>(*this), v};
    }

    constexpr C drop_alternative() const { return *this; }

    constexpr auto map_alternative(auto op) const
    {
      auto mapped = op(alternative);
      C c = *this;
      return or_<C, decltype(mapped)>{c, mapped};
    }

    template <typename Tgt>
    constexpr auto bit_cast_alternative(as<Tgt>) const
    {
      if constexpr (simd_value<V>) return map_alternative([](auto v) { return _::bit_cast_impl(current_api, v, as<wide<Tgt, width_v<V>>>{}); });
      else                         return map_alternative([](auto v) { return _::bit_cast_impl(current_api, v, as<Tgt>{}); });
    }

    //! Inserts a conditional expression with alternative into a output stream
    template<typename Ch, typename Ct>
    friend auto& operator<<(std::basic_ostream<Ch,Ct>& os, or_ const& c)
    {
      os << static_cast<C const&>(c);
      return os << " else ( " << c.alternative << " )";
    }

    //! Value to use as an alternative
    V alternative;
  };

  //================================================================================================
  //! @brief Extensible wrapper for SIMD conditional
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //! eve::if_ wraps a eve::logical value so that it can be either extended with an
  //! alternative value or an helper to optimize conditional operations evaluation.
  //!
  //! @tparam C Type of the wrapped eve::logical value
  //================================================================================================
  template<typename C> struct if_
  {
    static constexpr bool has_alternative = false;
    static constexpr bool is_inverted     = false;
    static constexpr bool is_complete     = false;

    //! Constructs a conditional expression from an eve::logical value or a `bool`
    if_(C c) requires(std::same_as<C, bool> || logical_value<C>) : condition_(c) {}

    //==============================================================================================
    //! @brief Extends a conditional expression with an alternative value
    //! \include{doc} common/conditional.else.hpp
    //==============================================================================================
    template<typename V> EVE_ABI auto else_(V const& v) const  {  return or_(*this,v);  }

    //! Computes the eve::logical_value of the current conditional for values of type `T`
    template<typename T> EVE_ABI auto mask(eve::as<T> const&) const
    {
      if constexpr( product_type<element_type_t<T>> || (simd_value<C> && !simd_value<T>) )
      {
        return condition_;
      }
      else
      {
        using l_t = as_logical_t<T>;
        using l_e = element_type_t<l_t>;

        if      constexpr( std::same_as<C, l_t> )  return condition_;
        else if constexpr( logical_simd_value<C> ) return _::call_convert(condition_, as<l_e> {});
        else                                       return l_t(condition_);
      }
    }

    //! Inserts a eve::if_ conditional expression into a output stream
    template<typename Ch, typename Ct>
    friend auto& operator<<(std::basic_ostream<Ch,Ct>& os, if_ const& c)
    {
      return os << "if( " << c.condition_ << " )";
    }

    //! Stored logical value
    C condition_;
  };

  //================================================================================================
  //! @struct ignore_all_
  //! @brief  Conditional expression selecting no lane from a eve::simd_value
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //! @see    eve::ignore_all
  //================================================================================================
  struct ignore_all_
  {
    static constexpr bool has_alternative = false;
    static constexpr bool is_inverted     = false;
    static constexpr bool is_complete     = true;

    //==============================================================================================
    //! @brief Extends a conditional expression with an alternative value
    //! \include{doc} common/conditional.else.hpp
    //==============================================================================================
    template<typename V>
    EVE_ABI constexpr auto else_(V const& v) const  {  return or_(*this,v);  }

    //! Computes the eve::logical_value associated to the current conditional
    template<typename T> EVE_ABI auto mask(eve::as<T> const& tgt) const
    {
      return _::to_logical(*this, tgt);
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t offset(eve::as<T> const&) const
    {
      return 0;
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t roffset(eve::as<T> const&) const
    {
      return T::size();
    }

    //! Number of lanes to be left unmasked
    template<typename T> EVE_ABI constexpr std::ptrdiff_t count(eve::as<T> const&) const
    {
      return 0ULL;
    }

    //! Checks equality between two eve::ignore_all_ instances
    constexpr bool friend operator==(ignore_all_ const&, ignore_all_ const&) = default;

    //! Inserts a eve::ignore_all_ conditional expression into a output stream
    template<typename Ch, typename Ct>
    friend auto& operator<<(std::basic_ostream<Ch,Ct>& os, ignore_all_ const&)
    {
      return os << "ignore_all";
    }

  };

  //! Object representing the eve::ignore_all_ conditional expression
  inline constexpr ignore_all_ ignore_all  = {};

  //================================================================================================
  //! @struct ignore_none_
  //! @brief  Conditional expression selecting all lanes from a eve::simd_value
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //! @see    eve::ignore_none
  //================================================================================================
  struct ignore_none_
  {
    static constexpr bool has_alternative = false;
    static constexpr bool is_inverted     = true;
    static constexpr bool is_complete     = true;

    //==============================================================================================
    //! @brief Extends a conditional expression with an alternative value
    //! \include{doc} common/conditional.else.hpp
    //==============================================================================================
    template<typename V>
    EVE_ABI constexpr auto else_([[maybe_unused]] V v) const  {  return *this;  }

    //! Computes the eve::logical_value associated to the current conditional
    template<typename T> EVE_ABI auto mask(eve::as<T> const& tgt) const
    {
      return _::to_logical(*this, tgt);
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t offset(eve::as<T> const&) const
    {
      return 0;
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t roffset(eve::as<T> const&) const
    {
      return 0;
    }

    //! Number of lanes to be left unmasked
    template<typename T> EVE_ABI constexpr std::ptrdiff_t count(eve::as<T> const&) const
    {
      return T::size();
    }

    //! Checks equality between two eve::ignore_none_ instances
    constexpr bool friend operator==(ignore_none_ const&, ignore_none_ const&) = default;

    //! Inserts a eve::ignore_none_ conditional expression into a output stream
    template<typename Ch, typename Ct>
    friend auto& operator<<(std::basic_ostream<Ch,Ct>& os, ignore_none_ const&)
    {
      return os << "ignore_none";
    }
  };

  //! Object representing the eve::ignore_none_ conditional expression
  inline constexpr ignore_none_  ignore_none = {};

  //================================================================================================
  //! @struct keep_first
  //! @brief  Conditional expression selecting the *k* first lanes from a eve::simd_value
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //================================================================================================
  struct keep_first
  {
    static constexpr bool has_alternative = false;
    static constexpr bool is_inverted     = false;
    static constexpr bool is_complete     = false;

    //! Construct an eve::relative_conditional_expr that will keep the *n* first lanes
    EVE_ABI constexpr explicit keep_first(std::ptrdiff_t n) noexcept : count_(n)
    {
      EVE_ASSERT(n >= 0, "[eve::keep_first] Invalid count");
    }

    template<typename T>
    EVE_ABI constexpr void check_mask(eve::as<T>) const
    {
      EVE_ASSERT(count_ <= T::size(), "[eve::keep_first] Invalid count");
    }

    //==============================================================================================
    //! @brief Extends a conditional expression with an alternative value
    //! \include{doc} common/conditional.else.hpp
    //==============================================================================================
    template<typename V>
    EVE_ABI constexpr auto else_(V const& v) const  {  return or_(*this,v);  }

    //! Computes the eve::logical_value associated to the current conditional
    template<typename T> EVE_ABI as_logical_t<T> mask(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return _::to_logical(*this, tgt);
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t offset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return 0;
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t roffset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return T::size() - count_;
    }

    //! Number of lanes to be left unmasked
    template<typename T> EVE_ABI constexpr std::ptrdiff_t count(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return count_;
    }

    //! Checks equality between two eve::keep_first instances
    constexpr bool friend operator==(keep_first const&, keep_first const&) = default;

    //! Inserts a eve::keep_first conditional expression into a output stream
    template<typename Ch, typename Ct>
    friend auto& operator<<(std::basic_ostream<Ch,Ct>& os, keep_first const& c)
    {
      return os << "keep_first( " << c.count_ << " )";
    }

    std::ptrdiff_t count_;
  };

  //================================================================================================
  //! @struct ignore_last
  //! @brief  Conditional expression ignoring the *k* last lanes from a eve::simd_value
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //================================================================================================
  struct ignore_last
  {
    static constexpr bool has_alternative = false;
    static constexpr bool is_inverted     = false;
    static constexpr bool is_complete     = false;

    //! Construct an eve::relative_conditional_expr that will ignore the *n* last lanes
    EVE_ABI constexpr explicit ignore_last(std::ptrdiff_t n) noexcept : count_(n)
    {
      EVE_ASSERT(n >= 0, "[eve::ignore_last] Invalid count");
    }

    template<typename T>
    EVE_ABI constexpr void check_mask(eve::as<T>) const
    {
      EVE_ASSERT(count_ <= T::size(), "[eve::ignore_last] Invalid count");
    }

    //==============================================================================================
    //! @brief Extends a conditional expression with an alternative value
    //! \include{doc} common/conditional.else.hpp
    //==============================================================================================
    template<typename V>
    EVE_ABI constexpr auto else_(V const& v) const  {  return or_(*this,v);  }

    //! Computes the eve::logical_value associated to the current conditional
    template<typename T> EVE_ABI as_logical_t<T> mask(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return _::to_logical(*this, tgt);
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t offset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return 0;
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t roffset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return count_;
    }

    //! Number of lanes to be left unmasked
    template<typename T> EVE_ABI constexpr std::ptrdiff_t count(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return T::size() - count_;
    }

    //! Checks equality between two eve::ignore_last instances
    constexpr bool friend operator==(ignore_last const&, ignore_last const&) = default;

    //! Inserts a eve::ignore_last conditional expression into a output stream
    template<typename Ch, typename Ct>
    friend auto& operator<<(std::basic_ostream<Ch,Ct>& os, ignore_last const& c)
    {
      return os << "ignore_last( " << c.count_ << " )";
    }

    std::ptrdiff_t count_;
  };

  //================================================================================================
  //! @struct keep_last
  //! @brief  Conditional expression keeping the *k* last lanes from a eve::simd_value
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //================================================================================================
  struct keep_last
  {
    static constexpr bool has_alternative = false;
    static constexpr bool is_inverted     = false;
    static constexpr bool is_complete     = false;

    EVE_ABI constexpr explicit keep_last(std::ptrdiff_t n) noexcept : count_(n)
    {
      EVE_ASSERT(n >= 0, "[eve::keep_last] Invalid count");
    }

    template<typename T>
    EVE_ABI constexpr void check_mask(eve::as<T>) const
    {
      EVE_ASSERT(count_ <= T::size(), "[eve::keep_last] Invalid count");
    }

    //==============================================================================================
    //! @brief Extends a conditional expression with an alternative value
    //! \include{doc} common/conditional.else.hpp
    //==============================================================================================
    template<typename V>
    EVE_ABI constexpr auto else_(V const& v) const  {  return or_(*this,v);  }

    //! Computes the eve::logical_value associated to the current conditional
    template<typename T> EVE_ABI as_logical_t<T> mask(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return _::to_logical(*this, tgt);
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t offset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return T::size() - count_;
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t roffset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return 0;
    }

    //! Number of lanes to be left unmasked
    template<typename T> EVE_ABI constexpr std::ptrdiff_t count(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return count_;
    }

    //! Checks equality between two eve::keep_last instances
    constexpr bool friend operator==(keep_last const&, keep_last const&) = default;

    //! Inserts a eve::keep_last conditional expression into a output stream
    template<typename Ch, typename Ct>
    friend auto& operator<<(std::basic_ostream<Ch,Ct>& os, keep_last const& c)
    {
      return os << "keep_last( " << c.count_ << " )";
    }

    std::ptrdiff_t count_;
  };

  //================================================================================================
  //! @struct ignore_first
  //! @brief  Conditional expression ignoring the *k* first lanes from a eve::simd_value
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //================================================================================================
  struct ignore_first
  {
    static constexpr bool has_alternative = false;
    static constexpr bool is_inverted     = false;
    static constexpr bool is_complete     = false;

    EVE_ABI constexpr explicit ignore_first(std::ptrdiff_t n) noexcept : count_(n)
    {
      EVE_ASSERT(n >= 0, "[eve::ignore_first] Invalid count");
    }

    template<typename T>
    EVE_ABI constexpr void check_mask(eve::as<T>) const
    {
      EVE_ASSERT(count_ <= T::size(), "[eve::ignore_first] Invalid count");
    }

    //==============================================================================================
    //! @brief Extends a conditional expression with an alternative value
    //! \include{doc} common/conditional.else.hpp
    //==============================================================================================
    template<typename V>
    EVE_ABI constexpr auto else_(V const& v) const  {  return or_(*this,v);  }

    //! Computes the eve::logical_value associated to the current conditional
    template<typename T> EVE_ABI as_logical_t<T> mask(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return _::to_logical(*this, tgt);
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t offset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return count_;
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t roffset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return 0;
    }

    //! Number of lanes to be left unmasked
    template<typename T> EVE_ABI constexpr std::ptrdiff_t count(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return T::size() - count_;
    }

    //! Checks equality between two eve::ignore_first instances
    constexpr bool friend operator==(ignore_first const&, ignore_first const&) = default;

    //! Inserts a eve::ignore_first conditional expression into a output stream
    template<typename Ch, typename Ct>
    friend auto& operator<<(std::basic_ostream<Ch,Ct>& os, ignore_first const& c)
    {
      return os << "ignore_first( " << c.count_ << " )";
    }

    std::ptrdiff_t count_;
  };

  //================================================================================================
  //! @struct keep_between
  //! @brief  Conditional expression keeping all lanes between two position
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //================================================================================================
  struct keep_between
  {
    static constexpr bool has_alternative = false;
    static constexpr bool is_inverted     = false;
    static constexpr bool is_complete     = false;

    EVE_ABI constexpr keep_between(std::ptrdiff_t b, std::ptrdiff_t e) noexcept : begin_(b), end_(e)
    {
      EVE_ASSERT((b >= 0) && (b <= e), "[eve::keep_between] Invalid begin/end indices");
    }

    template<typename T>
    EVE_ABI constexpr void check_mask(eve::as<T>) const
    {
      EVE_ASSERT(end_ <= T::size(), "[eve::keep_between] Invalid begin/end indices");
    }

    //==============================================================================================
    //! @brief Extends a conditional expression with an alternative value
    //! \include{doc} common/conditional.else.hpp
    //==============================================================================================
    template<typename V>
    EVE_ABI constexpr auto else_(V const& v) const  {  return or_(*this,v);  }

    //! Computes the eve::logical_value associated to the current conditional
    template<typename T> EVE_ABI as_logical_t<T> mask(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return _::to_logical(*this, tgt);
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t offset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return begin_;
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t roffset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return T::size() - end_;
    }

    //! Number of lanes to be left unmasked
    template<typename T> EVE_ABI constexpr std::ptrdiff_t count(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return end_ - begin_;
    }

    //! Checks equality between two eve::keep_between instances
    constexpr bool friend operator==(keep_between const&, keep_between const&) = default;

    //! Inserts a eve::keep_between conditional expression into a output stream
    template<typename Ch, typename Ct>
    friend auto& operator<<(std::basic_ostream<Ch,Ct>& os, keep_between const& c)
    {
      return os << "keep_between( " << c.begin_ << ", " << c.end_ << " )";
    }

    std::ptrdiff_t begin_, end_;
  };

  //================================================================================================
  //! @struct ignore_extrema
  //! @brief  Conditional expression ignoring lanes at both extrema of a eve::simd_value
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //================================================================================================
  struct ignore_extrema
  {
    static constexpr bool has_alternative = false;
    static constexpr bool is_inverted     = false;
    static constexpr bool is_complete     = false;

    EVE_ABI constexpr ignore_extrema(std::ptrdiff_t b, std::ptrdiff_t e) noexcept
            : first_count_(b), last_count_(e)
    {
      EVE_ASSERT((b >= 0) && (e >= 0), "[eve::ignore_extrema] Invalid first/last indices");
    }

    //==============================================================================================
    //! @brief Extends a conditional expression with an alternative value
    //! \include{doc} common/conditional.else.hpp
    //==============================================================================================
    template<typename V>
    EVE_ABI constexpr auto else_(V const& v) const  {  return or_(*this,v);  }

    template<typename T>
    EVE_ABI constexpr void check_mask(eve::as<T>) const
    {
      EVE_ASSERT(first_count_ + last_count_ <= T::size(), "[eve::ignore_extrema] Invalid first/last indices");
    }

    //! Computes the eve::logical_value associated to the current conditional
    template<typename T> EVE_ABI as_logical_t<T> mask(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return _::to_logical(*this, tgt);
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t offset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return first_count_;
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t roffset(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return last_count_;
    }

    //! Number of lanes to be left unmasked
    template<typename T> EVE_ABI constexpr std::ptrdiff_t count(eve::as<T> tgt) const
    {
      check_mask(tgt);
      return T::size() - last_count_ - first_count_;
    }

    //! Checks equality between two eve::ignore_extrema instances
    constexpr bool friend operator==(ignore_extrema const&, ignore_extrema const&) = default;

    //! Inserts a eve::ignore_extrema conditional expression into a output stream
    template<typename Ch, typename Ct>
    friend auto& operator<<(std::basic_ostream<Ch,Ct>& os, ignore_extrema const& c)
    {
      return os << "ignore( first(" << c.first_count_ << "), last(" << c.last_count_ << ") )";
    }

    std::ptrdiff_t first_count_, last_count_;
  };

  EVE_ABI constexpr ignore_extrema operator&&( ignore_first a, ignore_last b) noexcept
  {
    return {a.count_, b.count_};
  }

  EVE_ABI constexpr ignore_extrema operator&&( ignore_last b, ignore_first a) noexcept
  {
    return a && b;
  }

  //================================================================================================
  //! @brief Conditional wrapper stating that at least one lane is kept
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //! eve::never_empty wraps a eve::relative_conditional_expr that keeps at least one lane.
  //! Callables that do not use this information receive the unwrapped conditional instead.
  //!
  //! @tparam C Type of the wrapped eve::relative_conditional_expr
  //================================================================================================
  template<relative_conditional_expr C> struct never_empty : C
  {
    static_assert(!std::same_as<C, ignore_all_>, "[eve::never_empty] ignore_all keeps no lane");

    EVE_ABI constexpr explicit never_empty(C const& c) noexcept : C(c) {}

    template<typename V> EVE_ABI constexpr auto else_(V const& v) const
    {
      return never_empty<decltype(C::else_(v))> {C::else_(v)};
    }

    template<typename V> EVE_ABI constexpr auto rebase(V v) const
    {
      return never_empty<decltype(C::rebase(v))> {C::rebase(v)};
    }

    EVE_ABI constexpr auto drop_alternative() const
    {
      return never_empty<decltype(C::drop_alternative())> {C::drop_alternative()};
    }

    EVE_ABI constexpr auto map_alternative(auto op) const
    {
      return never_empty<decltype(C::map_alternative(op))> {C::map_alternative(op)};
    }

    template<typename Tgt> EVE_ABI constexpr auto bit_cast_alternative(as<Tgt> tgt) const
    {
      return never_empty<decltype(C::bit_cast_alternative(tgt))> {C::bit_cast_alternative(tgt)};
    }

    template<typename T>
    EVE_ABI constexpr void check_not_empty([[maybe_unused]] eve::as<T> tgt) const
    {
      EVE_ASSERT(C::count(tgt) != 0, "[eve::never_empty] No lane is kept");
    }

    template<typename T> EVE_ABI auto mask(eve::as<T> tgt) const
    {
      check_not_empty(tgt);
      return C::mask(tgt);
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t offset(eve::as<T> tgt) const
    {
      check_not_empty(tgt);
      return C::offset(tgt);
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t roffset(eve::as<T> tgt) const
    {
      check_not_empty(tgt);
      return C::roffset(tgt);
    }

    template<typename T> EVE_ABI constexpr std::ptrdiff_t count(eve::as<T> tgt) const
    {
      check_not_empty(tgt);
      return C::count(tgt);
    }
  };

  //================================================================================================
  //! @brief Returns the conditional wrapped by eve::never_empty, or `c` itself
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //! @param  c   eve::conditional_expr
  //================================================================================================
  template<typename C> EVE_ABI constexpr C drop_never_empty(C c) { return c; }

  template<typename C> EVE_ABI constexpr C drop_never_empty(never_empty<C> c) { return c; }

  namespace _
  {
    template<typename C> inline constexpr bool is_never_empty = false;
    template<typename C> inline constexpr bool is_never_empty<never_empty<C>> = true;
  }

  //================================================================================================
  //! @brief Returns a conditional without an alternative
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //!
  //! @param  c   eve::conditional_expr
  //================================================================================================

  template <eve::relative_conditional_expr C>
  constexpr auto drop_alternative(C c) {
    if constexpr (!C::has_alternative) return c;
    else                               return c.drop_alternative();
  }

  //================================================================================================
  //! @brief Computes a transformed conditional
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //! Creates a eve::conditional_expr by applying an arbitrary operation `op` on `c`, thus
  //! modifying its alternate value if any is present.
  //!
  //! @param  c   eve::conditional_expr to transform
  //! @param  op  Unary callable object to apply
  //! @return A eve::conditional_expr of the same kind that `c` which alternative value, if
  //!         any is replaced by `op(c.alternative)`
  //================================================================================================
  template <eve::relative_conditional_expr C>
  auto map_alternative(C c, auto op)
  {
    if constexpr (!C::has_alternative) return c;
    else                               return c.map_alternative(op);
  }

  //================================================================================================
  //! @brief Computes a transformed conditional
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //! Creates a eve::conditional_expr by bitcasting the alternative value of `c` to a new type,
  //! `Tgt`, if any is present.
  //!
  //! @param  c   eve::conditional_expr to transform
  //! @param  tgt  [Target type](@ref eve::as)
  //! @return A eve::conditional_expr of the same kind that `c` which alternative value, if
  //!         any is replaced by the bitcast of `c.alternative` to `Tgt`
  //================================================================================================
  template <eve::relative_conditional_expr C, typename Tgt>
  auto bit_cast_alternative(C c, as<Tgt> tgt)
  {
    if constexpr (!C::has_alternative) return c;
    else                               return c.bit_cast_alternative(tgt);
  }

  //================================================================================================
  //! @brief Computes the reverse of a given eve::relative_conditional_expr
  //!
  //! **Required header:** `#include <eve/conditional.hpp>`
  //!
  //! For a given eve::relative_conditional_expr `c`, optimally computes the reverse
  //! eve::relative_conditional_expr for a given type `T`. For example, ignoring the first `N`
  //! lanes get reversed as ignoring the last `N` lanes.
  //!
  //! @param c    Condition to reverse
  //! @param tgt  [Wrapped type](@ref eve::as) of the expected output
  //!
  //! @return The exact semantic opposite of `c` with the same internal state.
  //!
  //! @groupheader{Example}
  //! @godbolt{doc/traits/reverse_conditional.cpp}
  //================================================================================================
  template <eve::relative_conditional_expr C, typename T>
  constexpr auto reverse_conditional(C c, eve::as<T> tgt)
  {
         if constexpr ( _::is_never_empty<C>            ) return never_empty{reverse_conditional(drop_never_empty(c), tgt)};
    else if constexpr ( C::is_complete                  ) return c;
    else if constexpr ( C::has_alternative              ) return reverse_conditional(c.base(), tgt).else_(c.alternative);
    else if constexpr ( std::same_as<C, keep_first>     ) return keep_last(c.count_);
    else if constexpr ( std::same_as<C, ignore_first>   ) return ignore_last(c.count_);
    else if constexpr ( std::same_as<C, keep_last>      ) return keep_first(c.count_);
    else if constexpr ( std::same_as<C, ignore_last>    ) return ignore_first(c.count_);
    else if constexpr ( std::same_as<C, keep_between>   ) return keep_between(T::size() - c.end_, T::size() - c.begin_);
    else if constexpr ( std::same_as<C, ignore_extrema> ) return ignore_extrema(c.last_count_, c.first_count_);
  }

  //================================================================================================
  //! @}
  //================================================================================================
}
