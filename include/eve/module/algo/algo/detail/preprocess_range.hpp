//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core.hpp>
#include <eve/module/algo/algo/concepts/eve_iterator.hpp>
#include <eve/module/algo/algo/concepts/detail.hpp>
#include <eve/module/algo/algo/traits.hpp>
#include <eve/detail/meta.hpp>

#include <iterator>
#include <type_traits>
#include <utility>

EVE_ALGO_NAMESPACE
{
  namespace _
  {
    template <typename I, typename S>
    concept pointer_iterator_sentinel =
      (std::is_pointer_v<I> || eve::_::is_aligned_ptr_v<I>) &&
      (std::is_pointer_v<S> || eve::_::is_aligned_ptr_v<S>) &&
      std::same_as<typename eve::pointer_traits<I>::value_type,
                   typename eve::pointer_traits<S>::value_type>;

    // True if an implementation exists for the given argument types: one of the base
    // implementations for a pointer/contiguous/iterator pair or a range, or a
    // user-provided customization found via ADL on the arguments.
    template <typename Options, typename Traits, typename... Args>
    concept preprocess_range_applicable =
      requires { preprocess_range_(eve::_::adl_helper, eve::current_api,
                                   std::declval<Options>(),
                                   std::declval<Traits>(), std::declval<Args>()...); };
  }

  template<typename Options>
  struct preprocess_range_t : callable<preprocess_range_t, Options>
  {
    // A single forwarding entry point. The actual overload set is the set of
    // `preprocess_range_(adl, arch, options, ...)` implementations (found by ADL on the
    // arguments); `_::preprocess_range_applicable` is the type-level statement that
    // such an implementation exists.
    template <typename Traits, typename... Args>
    EVE_ABI auto operator()(Traits traits_, Args &&...args) const
      requires _::preprocess_range_applicable<Options, Traits, Args...>
    {
      return EVE_DISPATCH_CALL_NT(traits_, EVE_FWD(args)...);
    }

    EVE_CALLABLE_OBJECT(preprocess_range_t, preprocess_range_);
  };

  inline constexpr auto preprocess_range = functor<preprocess_range_t>;

  template<typename Traits, typename I, typename S>
  struct preprocess_range_result
  {
    private:
    Traits   traits_;
    I        f_;
    S        l_;

    public:
    preprocess_range_result(Traits traits, I f, S l)
        : traits_(traits)
        , f_(f)
        , l_(l)
    {
    }

    Traits traits() const { return traits_; }

    I begin() const { return f_; }
    S end() const { return l_; }
  };
}
