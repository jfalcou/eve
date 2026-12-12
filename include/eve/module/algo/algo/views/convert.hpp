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
  //!  Behaviour for a specific iterator/range can be customized by adding an overload,
  //!  found via ADL on the iterator/range type:
  //!
  //!  @code{.cpp}
  //!  template <typename T>
  //!  EVE_FORCEINLINE friend auto convert_(eve::_::adl_helper_t const&, eve::cpu_ const&,
  //!                                       eve::callable_options auto const&,
  //!                                       my_rng self, eve::as<T> tgt);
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
  template<typename Wrapped, typename T>
  EVE_ABI auto convert_(eve::_::adl_helper_t const&, eve::cpu_ const&, eve::callable_options auto const&,
                        Wrapped &&wrapped, eve::as<T> tgt);

  // True if an implementation exists for a (wrapped value, target value type) pair:
  // the default implementation below, or a user-provided customization found via
  // ADL on the wrapped value.
  template <typename Options, typename Wrapped, typename T>
  concept convert_applicable =
    requires { convert_(eve::_::adl_helper, eve::current_api,
                        std::declval<Options>(),
                        std::declval<Wrapped>(), std::declval<eve::as<T>>()); };

  template<typename Options>
  struct convert_t : callable<convert_t, Options>
  {
    // A single forwarding entry point. The actual overload set is the set of
    // `convert_(adl, arch, options, ...)` implementations (found by ADL on the wrapped
    // value); `convert_applicable` is the type-level statement that such an
    // implementation exists.
    template <typename Wrapped, typename T>
    EVE_ABI auto operator()(Wrapped &&wrapped, eve::as<T> tgt) const
      requires convert_applicable<Options, Wrapped, T>
    {
      return EVE_DISPATCH_CALL_NT(EVE_FWD(wrapped), tgt);
    }

    EVE_CALLABLE_OBJECT(convert_t, convert_);
  };

  inline constexpr auto convert = functor<convert_t>;

  template<typename Wrapped, typename T>
  EVE_ABI auto convert_(eve::_::adl_helper_t const&, eve::cpu_ const&, eve::callable_options auto const&,
                        Wrapped &&wrapped, eve::as<T> tgt)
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
    EVE_ABI friend auto preprocess_range_(eve::_::adl_helper_t const&, eve::cpu_ const&, eve::callable_options auto const&,
                                          Traits tr, converting_range self)
    {
      auto tr_with_width = default_to(tr, traits {consider_types<T>});
      auto processed        = preprocess_range(tr_with_width, self.base);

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

    template <typename Traits>
    EVE_ABI
    friend auto preprocess_range_(eve::_::adl_helper_t const&, eve::cpu_ const&, eve::callable_options auto const&,
                                  Traits tr,
                                  converting_iterator f, converting_iterator l)
      requires (!iterator<I>)
    {
      return preprocess_range(tr, convert(as_range(f.base, l.base), as<T>{}));
    }

    template <typename Traits>
    EVE_ABI
    friend auto preprocess_range_(eve::_::adl_helper_t const&, eve::cpu_ const&, eve::callable_options auto const&,
                                  Traits tr,
                                  converting_iterator f, unaligned_me l)
      requires (!iterator<I>) && (!std::same_as<I, unaligned_t<I>>)
    {
      return preprocess_range(tr, convert(as_range(f.base, l.base), as<T>{}));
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

    // V is deduced so that this signature names no trait of the class being defined. The constraint
    // pins it to the one type the friend takes.
    template<typename V>
      requires ( iterator<I> && std::same_as<V, as_wide_t<T, iterator_width_v<I>>> )
    EVE_ABI friend auto store_equivalent_(eve::_::adl_helper_t const&, eve::cpu_ const&, eve::callable_options auto const&,
                                                relative_conditional_expr auto c,
                                                V v,
                                                converting_iterator self)
    {
      auto c1 = map_alternative(
        c,
        [](auto alt) { return eve::convert(alt, eve::as<value_type_t<I>>{}); }
      );

      auto v1 = eve::convert(v, eve::as<value_type_t<I>>{});

      return kumi::make_tuple(c1, v1, self.base);
    }
  };
}
