//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core.hpp>
#include <eve/module/algo/algo/traits.hpp>
#include <eve/module/algo/algo/concepts.hpp>

#include <eve/utility/assert.hpp>
#include <eve/utility/conditional.hpp>
#include <eve/detail/meta.hpp>

#include <array>

EVE_ALGO_NAMESPACE
{
  namespace _
  {
    struct for_each_iteration_common
    {
      template<typename Traits, typename I, typename S, typename Delegate>
       bool main_loop(Traits, I &f, S l, Delegate &delegate) const
          requires(get_unrolling<Traits>() == 1)
      {
        while( f != l )
        {
          if( delegate.step(f, eve::ignore_none, eve::index<0>) )
            return true;
          f += iterator_width_v<I>;
        }

        return false;
      }

      template <typename I, typename S, typename Delegate>
      struct small_steps_lambda
      {
          bool& should_break;
          I& f;
          S& l;
          Delegate& delegate;

          template <std::size_t i>
           bool operator()(std::integral_constant<std::size_t, i>)
          {
            if (f == l) return true;

            should_break = delegate.step(f, eve::ignore_none, eve::index<i>);
            f += iterator_width_v<I>;
            return should_break;
          }
      };

      template<typename Traits, typename I, typename S, typename Delegate>
       bool main_loop(Traits, I &f, S l, Delegate &delegate) const
          requires(get_unrolling<Traits>() > 1)
      {
        static constexpr std::ptrdiff_t unrolling = get_unrolling<Traits>();

        // In order to optimise for smaller ranges we not only finish but start with
        // single steps as well.
        // This does not matter for really big ranges but for when we hit a tiny range,
        // not doing the full unrolling can be helpful.
        while( true )
        {
          // single steps
          bool should_break = false;

          small_steps_lambda<I, S, Delegate> single_steps {should_break, f, l, delegate};

          if( !eve::_::unroll<unrolling>([&](auto i) { return !single_steps(i); }) )
          {
            return should_break;
          }

          std::ptrdiff_t big_steps_count = (l - f) / (iterator_width_v<I> * unrolling);

          while( big_steps_count )
          {
            std::array<I, unrolling> arr;
            eve::_::unroll<unrolling>([&](auto idx) mutable {
              arr[idx()] = f;
              f += iterator_width_v<I>;
            });
            if( delegate.unrolled_step(arr) )
              return true;
            --big_steps_count;
          }
        }
      }
    };

    template <typename Traits, iterator I, sentinel_for<I> S>
    struct for_each_iteration_precise_f_l : for_each_iteration_common
    {
      Traits traits;
      I base;
      I f;
      S l;

      for_each_iteration_precise_f_l(Traits t, I i, S s) :
        traits(t), base(i), f(i), l(s)
      {
        EVE_ASSERT(((l - f) % iterator_width_v<I> == 0),
          " len of the range is no divisible by width " <<
          "when `divisible by width is passed`: " <<
          "l - f: " << (l - f) << " iterator_width_v<I>: " << iterator_width_v<I>);
      }

      template <typename Delegate>
       void operator()(Delegate& delegate)
      {
        main_loop(traits, f, l, delegate);
      }
    };

    template <typename Traits, iterator I, sentinel_for<I> S>
    struct for_each_iteration_precise_f : for_each_iteration_common
    {
      Traits traits;
      I base;
      I f;
      S l;

      for_each_iteration_precise_f(Traits t, I i, S s) :
        traits(t), base(i), f(i), l(s) {}

      template <typename Delegate>
       void operator()(Delegate& delegate)
      {

        I precise_l = f + (((l - f) / iterator_width_v<I>) * iterator_width_v<I>);

        if (main_loop(traits, f, precise_l, delegate)) return;

        if (precise_l == l) return;

        eve::keep_first ignore{l - precise_l};
        delegate.step(f, eve::never_empty {ignore}, eve::index<0>);
      }
    };

    template <typename Traits, iterator I, sentinel_for<I> S>
    struct for_each_iteration_aligning : for_each_iteration_common
    {
      Traits traits;
      partially_aligned_t<I> base;
      I f;
      S l;

      for_each_iteration_aligning(Traits t, I i, S s) :
        traits(t), base(i.previous_partially_aligned()), f(i), l(s) {}

      template<typename Delegate>
       void operator()(Delegate &delegate)
      {
        auto aligned_f = base;
        auto aligned_l = (f + (l - f)).previous_partially_aligned();

        eve::ignore_first ignore_first {f - aligned_f};

        if( aligned_f != aligned_l )
        {
          // first chunk, maybe partial
          if( delegate.step(aligned_f, eve::never_empty {ignore_first}, eve::index<0>) )
            return;
          ignore_first = eve::ignore_first {0};
          aligned_f += iterator_width_v<I>;

          if( main_loop(traits, aligned_f, aligned_l, delegate) )
            return;

          if( aligned_l == l )
            return;
        }

        eve::ignore_last ignore_last {aligned_l + iterator_width_v<I> - l};
        delegate.step(aligned_l, eve::never_empty {ignore_first && ignore_last}, eve::index<0>);
      }
    };
  }

  struct
  {
    template <typename Traits, iterator I, sentinel_for<I> S>
    auto operator()(Traits traits, I f, S l) const
    {
      EVE_ASSERT(f != l, "for_each_iteration requires a non-empty range");
      if constexpr (!Traits::contains(no_aligning) && !partially_aligned_iterator<I> ) return _::for_each_iteration_aligning{traits, f, l};
      else if constexpr (Traits::contains(divisible_by_width)                          ) return _::for_each_iteration_precise_f_l{traits, f, l};
      else                                                                                  return _::for_each_iteration_precise_f{traits, f, l};
    }
  } inline constexpr for_each_iteration;
}
