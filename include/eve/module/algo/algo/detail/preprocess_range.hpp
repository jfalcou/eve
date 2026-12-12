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
  using eve::_::adl_helper_t;

  namespace _
  {
    template <typename I, typename S>
    concept pointer_iterator_sentinel =
      (std::is_pointer_v<I> || eve::_::is_aligned_ptr_v<I>) &&
      (std::is_pointer_v<S> || eve::_::is_aligned_ptr_v<S>) &&
      std::same_as<typename eve::pointer_traits<I>::value_type,
                   typename eve::pointer_traits<S>::value_type>;
  }

  template<typename Options>
  struct preprocess_range_t : callable<preprocess_range_t, Options>
  {
    EVE_CALLABLE_OBJECT(preprocess_range_t, preprocess_range_);

    // A single forwarding entry point. The actual overload set is the set of
    // `preprocess_range_(adl, arch, options, ...)` implementations (found by ADL on the
    // arguments); the constraint below is the type-level statement that such an
    // implementation exists.
    template <typename Traits, typename... Args>
    EVE_ABI auto operator()(Traits traits_, Args &&...args) const
      requires requires { deferred_call(eve::current_api, this->options(), traits_, EVE_FWD(args)...); }
    {
      return EVE_DISPATCH_CALL_NT(traits_, EVE_FWD(args)...);
    }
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
