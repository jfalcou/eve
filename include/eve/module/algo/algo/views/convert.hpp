//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/concepts.hpp>
#include <eve/module/core.hpp>
#include <eve/module/algo/algo/concepts/relaxed.hpp>
#include <eve/module/algo/algo/concepts/types_to_consider.hpp>
#include <eve/module/algo/algo/iterator_helpers.hpp>
#include <eve/module/algo/algo/range_ref.hpp>

#include <eve/traits.hpp>

EVE_ALGO_VIEWS_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_views
  //! @{
  //!   @struct converting_iterator
  //!   @brief An adapter over a `relaxed_iterator` that converts it's values to T.
  //!   Should be created via `convert`.
  //!
  //!    **Required header:** `#include <eve/module/algo/algo/views/convert.hpp>`
  //!
  //!    Has a shorthand `eve::views::converting_iterator` in `<eve/views/convert.hpp>`.
  //! @}
  //================================================================================================

  template <relaxed_iterator I, typename T>
  struct converting_iterator;

  //================================================================================================
  //! @addtogroup eve_views
  //! @{
  //!   @struct converting_range
  //!   @brief An adapter over a `relaxed_range` that converts it's values to T.
  //!   Should be created via `convert`.
  //!
  //!    **Required header:** `#include <eve/module/algo/algo/views/convert.hpp>`
  //!
  //!    Has a shorthand `eve::views::converting_range` in `<eve/views/convert.hpp>`.
  //! @}
  //================================================================================================

  template <non_owning_range R, typename T>
  struct converting_range;

  //================================================================================================
  //! @addtogroup eve_views
  //! @{
  //!   @var convert
  //!   @brief Takes an iterator or a range and returns an adapter that has a provided value type.
  //!
  //!  @code{.cpp} eve::algo::views::convert(it_or_r, eve::as<int>{}); @endcode
  //!
  //!  Behaviour for a specific iterator/range can be customized by adding a
  //!  `convert(eve::as<T>)` member function to it:
  //!
  //!  @code{.cpp}
  //!  template <typename T>
  //!  EVE_ABI auto convert(eve::as<T> tgt) const;
  //!  @endcode
  //!
  //!    **Required header:** `#include <eve/module/algo/algo/views/convert.hpp>`
  //!
  //!    Has a shorthand `eve::views::convert` in `<eve/views/convert.hpp>`.
  //! @}
  //================================================================================================


  // Default convert implementation: wrap the value in a converting_range/converting_iterator
  // adapter, or return it as is when it already has the target value type.
  // (Defined below the `convert` object so that it can dispatch recursively through it.)
  // Named `views_convert_` (not `convert_`) so `EVE_CALLABLE_OBJECT`'s ADL does not pull
  // in the core `eve::convert` implementation set, which would win for e.g. `zip_range`.
  // The constraint mirrors the member-or-default dispatch so unsupported types are
  // rejected at the type level.
  template<typename Wrapped, typename T>
    requires ( requires(Wrapped&& w, eve::as<T> t) { EVE_FWD(w).convert(t); }
            || relaxed_range<Wrapped>
            || relaxed_iterator<std::remove_cvref_t<Wrapped>> )
  EVE_ABI auto views_convert_(EVE_REQUIRES(eve::cpu_), eve::callable_options auto const&,
                              Wrapped &&wrapped, eve::as<T> tgt);

  template<typename Options>
  struct convert_t : callable<convert_t, Options>
  {
    // Store-shaped entry point; forwards to the `views_convert_` implementation (the
    // member-or-default dispatcher found by ADL). Constrained to mirror its rules.
    template <typename Wrapped, typename T>
    EVE_ABI auto operator()(Wrapped &&wrapped, eve::as<T> tgt) const
      requires requires { this->deferred_call(eve::current_api, this->options(), EVE_FWD(wrapped), tgt); }
    {
      return EVE_DISPATCH_CALL_NT(EVE_FWD(wrapped), tgt);
    }

    EVE_CALLABLE_OBJECT(convert_t, views_convert_);
  };

  inline constexpr auto convert = functor<convert_t>;

  namespace _
  {
    // Default convert behavior: wrap the value in a converting_range/converting_iterator
    // adapter, or return it as is when it already has the target value type.
    // (Defined so that convert_zipped can reach the default without re-dispatching
    // through a zip's `convert` member.)
    template<typename Wrapped, typename T>
    EVE_ABI auto convert_wrap(Wrapped &&wrapped, eve::as<T> tgt)
    {
      if constexpr( relaxed_range<Wrapped> )
      {
        auto rng  = range_ref(EVE_FWD(wrapped));
        using Rng = decltype(rng);

             if constexpr( std::same_as<value_type_t<Rng>, T>              ) return rng;
        else if constexpr( eve::_::instance_of<Rng, converting_range> ) return convert(rng.base, tgt);
        else                                                          return converting_range<Rng, T> {rng};
      }
      else
      {
        using I = std::remove_cvref_t<Wrapped>;
             if constexpr( std::same_as<value_type_t<I>, T>                 ) return wrapped;
        else if constexpr( eve::_::instance_of<I, converting_iterator> ) return convert(wrapped.base, tgt);
        else                                                        return converting_iterator<I, T> {wrapped};
      }
    }
  }

  // Member-or-default dispatcher (implementation of `views::convert`).
  template<typename Wrapped, typename T>
    requires ( requires(Wrapped&& w, eve::as<T> t) { EVE_FWD(w).convert(t); }
            || relaxed_range<Wrapped>
            || relaxed_iterator<std::remove_cvref_t<Wrapped>> )
  EVE_ABI auto views_convert_(EVE_REQUIRES(eve::cpu_), eve::callable_options auto const&,
                              Wrapped &&wrapped, eve::as<T> tgt)
  {
    if constexpr (requires { EVE_FWD(wrapped).convert(tgt); })
      return EVE_FWD(wrapped).convert(tgt);
    else
      return _::convert_wrap(EVE_FWD(wrapped), tgt);
  }

  template <non_owning_range R, typename T>
  struct converting_range
  {
    R base;

    using is_non_owning = void;

    using types_to_consider = kumi::result::cat_t<
      kumi::tuple<T>, types_to_consider_for_t<R>>;

    EVE_ABI auto begin() const { return convert(base.begin(), eve::as<T>{}); }
    EVE_ABI auto end()   const { return convert(base.end(),   eve::as<T>{}); }

    template<typename Traits>
    EVE_ABI auto preprocess_range(Traits tr) const
    {
      auto tr_with_width = default_to(tr, traits {consider_types<T>});
      auto processed     = eve::algo::preprocess_range(tr_with_width, base);

      auto ret_tr = drop_key(consider_types_key, processed.traits());

      return preprocess_range_result {
          ret_tr, convert(processed.begin(), as<T>{}), convert(processed.end(), as<T>{})
      };
    }
  };

  template <relaxed_iterator I, typename T>
  struct converting_iterator : operations_with_distance
  {
    I base;
    using value_type = T;
    using types_to_consider = kumi::result::cat_t<kumi::tuple<T>, types_to_consider_for_t<I>>;
    using unaligned_me = converting_iterator<unaligned_t<I>, T>;

    converting_iterator() = default;

    EVE_ABI explicit converting_iterator(I b) : base(b) {}

    template <std::convertible_to<I> I1>
    converting_iterator(converting_iterator<I1, T> x) : base(x.base) {}

    EVE_ABI auto unalign() const noexcept { return convert(eve::unalign(base), as<T>{}); }
    EVE_ABI auto read()    const noexcept { return eve::convert(eve::read(base)   , as<T>{}); }

    EVE_ABI void write(T v) const noexcept
    {
      eve::write(eve::convert(v, as<value_type_t<I>>{}),base);
    }

    template <relaxed_sentinel_for<I> I1>
    EVE_ABI bool operator==(converting_iterator<I1, T> y) const
    {
      return base == y.base;
    }

    template <relaxed_sentinel_for<I> I1>
    EVE_ABI auto operator<=>(converting_iterator<I1, T> y) const
    {
      return spaceship_helper(base, y.base);
    }

    EVE_ABI auto& operator+=(std::ptrdiff_t n)
    {
      base += n;
      return *this;
    }

    EVE_ABI friend std::ptrdiff_t operator-(converting_iterator const & x, converting_iterator const & y)
    {
      return x.base - y.base;
    }

    EVE_ABI friend std::ptrdiff_t operator-(converting_iterator const & x, unaligned_me const & y)
      requires (!std::same_as<I, unaligned_t<I>>)
    {
      return x.base - y.base;
    }

    // not eve::iterator

    template <typename Traits, relaxed_sentinel_for<I> I1>
      requires (!iterator<I>)
    EVE_ABI auto preprocess_range(Traits tr, converting_iterator<I1, T> l) const
    {
      return eve::algo::preprocess_range(tr, convert(as_range(base, l.base), as<T>{}));
    }

    // eve::iterator -------------
    EVE_ABI auto previous_partially_aligned() const
      requires iterator<I>
    {
      return convert(base.previous_partially_aligned(), eve::as<T>{});
    }

    EVE_ABI auto next_partially_aligned() const
      requires iterator<I>
    {
      return convert(base.next_partially_aligned(), eve::as<T>{});
    }

    static constexpr width_type iterator_width() requires iterator<I>
    { return I::iterator_width(); }

    template <typename _Width>
    EVE_ABI auto width_cast(_Width N) const
      requires iterator<I>
    {
      return convert(base.width_cast(N), eve::as<T>{});
    }

    // converting_iterator is still incomplete here, so the type is spelled from T and I.
    template<callable_options O>
    requires iterator<I>
    EVE_ABI auto load(O const& opts, as<as_wide_t<T, iterator_width_v<I>>>) const
    {
      auto new_c = map_alternative(
        opts[condition_key],
        [](auto alt) { return eve::convert(alt, as<value_type_t<I>>{}); }
      );

      return eve::convert(eve::load[opts][new_c](base, as<wide_value_type_t<I>>{}), as<T>{});
    }

    // V is deduced so that this signature names no trait of the class being defined.
    template<typename V>
      requires ( iterator<I> && std::same_as<V, as_wide_t<T, iterator_width_v<I>>> )
    EVE_ABI auto store_equivalent(relative_conditional_expr auto c, V v) const
    {
      auto c1 = map_alternative(
        c,
        [](auto alt) { return eve::convert(alt, eve::as<value_type_t<I>>{}); }
      );

      auto v1 = eve::convert(v, eve::as<value_type_t<I>>{});

      return kumi::make_tuple(c1, v1, base);
    }
  };
}
