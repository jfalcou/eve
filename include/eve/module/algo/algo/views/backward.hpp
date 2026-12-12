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
  //!   @struct backward_iterator
  //!   @brief An adapter over a `relaxed_iterator` that replaces going forward with going backward.
  //!   For semantic of `reverse` you should use `eve::algo::views::reverse` this is just a helper to do
  //!   backward algorithms.
  //!   Should be created by a call to `eve::algo::views::backward`.
  //!
  //!   NOTE: at this point convert(backward) will not do anything smart.
  //!
  //!    **Required header:** `#include <eve/module/algo/algo/views/backward.hpp>`
  //!
  //!    Has a shorthand `eve::views::backward_iterator` in `<eve/views/backward.hpp>`.
  //================================================================================================

  template <relaxed_iterator I>
  struct backward_iterator;
  //================================================================================================
  //! @}
  //================================================================================================

  //================================================================================================
  //! @addtogroup eve_views
  //! @{
  //!   @struct backward_range
  //!   @brief An adapter over a `relaxed_range` that replaces going forward with going backward.
  //!   For semantic of `reverse` you should use `eve::algo::views::reverse` this is just a helper to do
  //!   backward algorithms.
  //!   Should be created by a call to `eve::algo::views::backward`.
  //!
  //!   NOTE: at this point convert(backward) will not do anything smart.
  //!
  //!    **Required header:** `#include <eve/module/algo/algo/views/backward.hpp>`
  //!
  //!    Has a shorthand `eve::views::backward_range` in `<eve/views/backward.hpp>`.
  //================================================================================================

  template <non_owning_range R>
  struct backward_range;
  //================================================================================================
  //! @}
  //================================================================================================


  //================================================================================================
  //! @addtogroup eve_views
  //! @{
  //!   @var backward
  //!   @brief Takes an iterator or a range and returns an adapter for backward iteration.
  //!   For semantic of `reverse` you should use `eve::algo::views::reverse` this is just a helper to do
  //!   backward algorithms.
  //!
  //!  @code{.cpp} eve::algo::views::backward(it_or_r); @endcode
  //!
  //!    **Required header:** `#include <eve/module/algo/algo/views/backward.hpp>`
  //!
  //!    Has a shorthand `eve::views::backward` in `<eve/views/backward.hpp>`.
  //================================================================================================

  struct backward_
  {
    template <typename Wrapped>
    auto operator()(Wrapped&& wrapped) const
    {
      if constexpr( relaxed_range<Wrapped> )
      {
        auto rng  = range_ref(EVE_FWD(wrapped));
        using Rng = decltype(rng);

        if constexpr(eve::_::instance_of<Rng, backward_range>) return rng.base;
        else                                                        return backward_range<Rng>{rng};
      }
      else
      {
        using I = std::remove_cvref_t<Wrapped>;

        if constexpr(eve::_::instance_of<I, backward_iterator>)  return wrapped.base;
        else                                                          return backward_iterator<I>{wrapped};
      }
    }
  } constexpr backward;


  template <relaxed_iterator I>
  struct backward_iterator : operations_with_distance
  {
    using value_type = value_type_t<I>;
    using types_to_consider = types_to_consider_for_t<I>;
    using unaligned_me = backward_iterator<unaligned_t<I>>;

    I base;

    backward_iterator() = default;

    EVE_ABI explicit backward_iterator(I b) : base(b) {}

    template <std::convertible_to<I> I1>
    EVE_ABI backward_iterator(backward_iterator<I1> x) : base(x.base) {}

    EVE_ABI auto unalign()  const noexcept { return backward(eve::unalign(base));       }
    EVE_ABI auto read()     const noexcept { return eve::read(eve::unalign(base) - 1);  }

    EVE_ABI void write(value_type v) const noexcept { eve::write(v, eve::unalign(base) - 1); }

    template <relaxed_sentinel_for<I> I1>
    EVE_ABI bool operator==(backward_iterator<I1> y) const
    {
      return base == y.base;
    }

    template <relaxed_sentinel_for<I> I1>
    EVE_ABI auto operator<=>(backward_iterator<I1> y) const
    {
      return spaceship_helper(y.base, base);
    }

    EVE_ABI auto& operator+=(std::ptrdiff_t n)
    {
      base -= n;
      return *this;
    }

    EVE_ABI friend std::ptrdiff_t operator-(backward_iterator const & x, backward_iterator const & y)
    {
      return y.base - x.base;
    }

    EVE_ABI friend std::ptrdiff_t operator-(backward_iterator const & x, backward_iterator const & y)
      requires (!std::same_as<I, unaligned_t<I>>)
    {
      return y.base - x.base;
    }

    // not eve::iterator--------------------
    template <typename Traits>
    EVE_ABI
    friend auto preprocess_range_(eve::_::adl_helper_t const&, eve::cpu_ const&, eve::callable_options auto const&,
                                  Traits tr,
                                  backward_iterator f, backward_iterator l)
      requires (!iterator<I>)
    {
      return preprocess_range(tr, backward(as_range(l.base, f.base)));
    }

    template <typename Traits>
    EVE_ABI
    friend auto preprocess_range_(eve::_::adl_helper_t const&, eve::cpu_ const&, eve::callable_options auto const&,
                                  Traits tr,
                                  backward_iterator f, unaligned_me l)
      requires (!iterator<I>) && (!std::same_as<I, unaligned_t<I>>)
    {
      return preprocess_range(tr, backward(as_range(l.base, f.base)));
    }

    // eve::iterator -----------------
    EVE_ABI auto previous_partially_aligned() const
      requires iterator<I>
    {
      return backward(base.next_partially_aligned());
    }

    EVE_ABI auto next_partially_aligned() const
      requires iterator<I>
    {
      return backward(base.previous_partially_aligned());
    }

    static constexpr width_type iterator_width() requires iterator<I>
    { return I::iterator_width(); }

    template <typename _Width>
    EVE_ABI auto width_cast(_Width N) const
      requires iterator<I>
    {
      return backward(base.width_cast(N));
    }

    template<callable_options O>
    EVE_ABI auto load(O const& opts, as<wide_value_type_t<I>> tgt) const
      requires iterator<I>
    {
      auto new_c = eve::reverse_conditional(opts[condition_key], tgt);
      return eve::load[opts][new_c](base - iterator_width_v<I>, tgt);
    }

    template<callable_options O>
    EVE_ABI void store(O const& opts, wide_value_type_t<I> v) const noexcept
      requires iterator<I> && writable_simd_compatible_ptr<I, wide_value_type_t<I>>
    {
      auto c = opts[condition_key];

      if constexpr (std::same_as<decltype(c), ignore_none_>)
      {
        eve::store(v, base - iterator_width_v<I>);
      }
      else
      {
        eve::store[eve::reverse_conditional(c, eve::as(v))](v, base - iterator_width_v<I>);
      }
    }
  };

  template <non_owning_range R>
  struct backward_range
  {
    R base;

    using is_non_owning = void;

    using types_to_consider = types_to_consider_for_t<R>;

    EVE_ABI auto begin() const { return backward(base.end()); }
    EVE_ABI auto end()   const { return backward(base.begin()); }

    template<typename Traits>
    EVE_ABI friend auto preprocess_range_(eve::_::adl_helper_t const&, eve::cpu_ const&, eve::callable_options auto const&,
                                          Traits tr, backward_range self)
    {
      auto processed        = preprocess_range(tr, self.base);

      return preprocess_range_result {
          processed.traits(), backward(processed.end()), backward(processed.begin())
      };
    }
  };
  //================================================================================================
  //! @}
  //================================================================================================
}
