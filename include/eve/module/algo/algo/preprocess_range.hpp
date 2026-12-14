//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core.hpp>
#include <eve/module/algo/algo/detail/preprocess_range.hpp>

#include <eve/module/algo/algo/ptr_iterator.hpp>
#include <eve/traits.hpp>

#include <iterator>
#include <memory>
#include <type_traits>
#include <utility>

EVE_ALGO_NAMESPACE
{
  namespace _
  {
    template <typename T, width_type A>
    auto ptr_to_iterator(eve::aligned_ptr<T, A> ptr)
    {
      return ptr_iterator<eve::aligned_ptr<T, A>, A>{ptr};
    }

    template <typename T>
    auto ptr_to_iterator(T* ptr)
    {
      constexpr auto N = eve::expected_width_v<std::remove_const_t<T>>;
      return ptr_iterator<T*, N>{ptr};
    }

    template <typename Traits, typename I>
    auto fix_up_width(Traits, I i)
    {
      if constexpr( iterator_width_v<I> != iteration_width_t<Traits, I> {}() )
      {
        using N = iteration_width_t<Traits, I>;
        auto i_ = i.width_cast(N {});
        return i_;
      }
      else
      {
        return i;
      }
    }
  }

  // Pointer/aligned pointer sentinel pair
  template <typename Traits, typename I_, typename S_>
    requires _::pointer_iterator_sentinel<I_, S_>
  EVE_ABI auto preprocess_range_(EVE_REQUIRES(eve::cpu_), eve::callable_options auto const&,
                                 Traits traits_, I_ f_, S_ l_)
  {
    // We have to force width here, because iterators
    // with different widths don't form a valid range.
    auto f = _::fix_up_width(traits_, _::ptr_to_iterator(f_));
    auto l = _::fix_up_width(traits_, _::ptr_to_iterator(l_));

    return preprocess_range(traits_, f, l);
  }

  template<typename Traits, std::contiguous_iterator I, typename S>
    requires ( !std::is_pointer_v<I> )
  EVE_ABI auto preprocess_range_(EVE_REQUIRES(eve::cpu_), eve::callable_options auto const&,
                                 Traits traits_, I f, S l)
  {
    auto* raw_f = std::to_address(f);
    auto* raw_l = raw_f + (l - f);

    return preprocess_range(traits_, raw_f, raw_l);
  }

  // Base case. Should validate that I, S are a valid iterator pair
  template<typename Traits, iterator I_, sentinel_for<I_> S_>
  EVE_ABI auto preprocess_range_(EVE_REQUIRES(eve::cpu_), eve::callable_options auto const&,
                                 Traits with_equivalents_, I_ f_, S_ l_)
  {
    // Member customization: the iterator performs its own preprocessing of the pair.
    if constexpr (requires { f_.preprocess_range(with_equivalents_, l_); })
      return f_.preprocess_range(with_equivalents_, l_);
    else
    {
      auto traits_ = process_equivalents(with_equivalents_);

      auto f = _::fix_up_width(traits_, f_);
      auto l = _::fix_up_width(traits_, l_);

      using I = decltype(f);
      using S = decltype(l);

      auto deduced = []
      {
        if constexpr( partially_aligned_iterator<I> &&
                      std::same_as<I, S> &&
                      !always_aligned_iterator<I> )
            return algo::traits(divisible_by_width);
        else return algo::traits();
      }();

      return preprocess_range_result { default_to(traits_, deduced), f, l};
    }
  }

  // Catch-all for relaxed iterators that are not eve::/std::contiguous iterators or
  // raw pointers: the pair is preprocessed by a `preprocess_range(traits, sentinel)`
  // member on the iterator (the old friend overloads, now members of the adapters).
  template<typename Traits, typename I_, typename S_>
    requires (!iterator<I_> && !std::contiguous_iterator<I_> && !_::pointer_iterator_sentinel<I_, S_>
              && requires(I_ f, S_ l, Traits tr) { f.preprocess_range(tr, l); })
  EVE_ABI auto preprocess_range_(EVE_REQUIRES(eve::cpu_), eve::callable_options auto const&,
                                 Traits with_equivalents_, I_ f_, S_ l_)
  {
    return f_.preprocess_range(with_equivalents_, l_);
  }

  // Range: try the per-range customization, else forward to the begin/end pair.
  // Constrained to mirror that dispatch so non-range types are cleanly rejected.
  template <typename Traits, typename Rng>
    requires ( requires(Traits tr, Rng&& r) { EVE_FWD(r).preprocess_range(tr); }
            || requires(Rng& r) { r.begin(); r.end(); } )
  EVE_ABI auto preprocess_range_(EVE_REQUIRES(eve::cpu_), eve::callable_options auto const&,
                                 Traits traits_, Rng&& rng)
  {
    if constexpr (requires { EVE_FWD(rng).preprocess_range(traits_); })
      return EVE_FWD(rng).preprocess_range(traits_);
    else
      return preprocess_range(traits_, rng.begin(), rng.end());
  }

  // FIX: 1629 - support common type and such
  template<typename Traits, typename... Rs>
  EVE_ABI auto temporary_preprocess_ranges_hack(Traits tr, Rs&&...rs)
  {
    constexpr auto to_consider = kumi::cat(get_types_to_consider_for<Traits, Rs> {}...);
    auto           traits2     = default_to(tr, traits {consider_types_key = to_consider});
    return kumi::tuple {preprocess_range(traits2, rs)...};
  }

}
