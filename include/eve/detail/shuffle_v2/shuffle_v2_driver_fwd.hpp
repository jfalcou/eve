//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/pattern.hpp>
#include <eve/detail/concepts.hpp>
#include <eve/detail/shuffle_v2/idxm.hpp>
#include <eve/detail/shuffle_v2/shuffle_v2_helpers.hpp>

EVE_NAMESPACE
{

template<typename Options>
struct shuffle_v2_driver_impl_t : callable<shuffle_v2_driver_impl_t, Options>
{
  EVE_CALLABLE_OBJECT(shuffle_v2_driver_impl_t, shuffle_v2_driver_impl_);

  template<typename... Args>
  EVE_ABI auto operator()(Args... args) const noexcept
  {
    return EVE_DISPATCH_CALL_NT(args...);
  }
};

inline constexpr auto shuffle_v2_driver_impl = functor<shuffle_v2_driver_impl_t>;

template<std::ptrdiff_t G> struct not_positive_group_size
{
  using is_shuffle_user_error = void;
};

template<typename... Ts> struct cant_shuffle_different_types
{
  using is_shuffle_user_error = void;
};

template<typename Pattern, typename G, typename... Ts> struct pattern_failed_validation
{
  using is_shuffle_user_error = void;
};

}

EVE_NAMESPACE::_
{

template<typename NativeSelector> struct shuffle_v2_driver
{
  NativeSelector selector;

  template<std::ptrdiff_t G, std::ptrdiff_t... I, simd_value T, typename... Ts>
   auto operator()(pattern_t<I...> p, eve::lanes_t<G> g, T x, Ts... xs) const noexcept
  {
    if constexpr( G <= 0 ) return not_positive_group_size<G> {};
    else if constexpr( !eve::_::all_the_same<T, Ts...> )
    {
      return cant_shuffle_different_types<T, Ts...> {};
    }
    else if constexpr( !_::idxm::validate_pattern(
                           eve::lanes<G>, pattern<I...>, eve::as<T> {}, eve::as<Ts> {}...) )
    {
      return pattern_failed_validation<pattern_t<I...>, lanes_t<G>, T, Ts...> {};
    }
    else { return shuffle_v2_driver_impl(selector, p, g, kumi::reverse(kumi::tuple {x, xs...})); }
  }

  template<pattern_formula Gen, std::ptrdiff_t G, simd_value T, typename... Ts>
   auto operator()(Gen, eve::lanes_t<G> g, T x, Ts... xs) const noexcept
      -> decltype(operator()(fix_pattern<T::size() / G>(Gen {}), g, x, xs...))
  {
    return operator()(fix_pattern<T::size() / G>(Gen {}), g, x, xs...);
  }

  template<std::ptrdiff_t... I>
   auto operator()(pattern_t<I...> p, simd_value auto x, auto... xs) const noexcept
      -> decltype(operator()(p, eve::lanes<1>, x, xs...))
  {
    return operator()(p, eve::lanes<1>, x, xs...);
  }

   auto
  operator()(pattern_formula auto gen, simd_value auto x, auto... xs) const noexcept
      -> decltype(operator()(gen, eve::lanes<1>, x, xs...))
  {
    return operator()(gen, eve::lanes<1>, x, xs...);
  }
};

auto reversed_call(auto const& f, auto... args) noexcept
{
  return kumi::apply(f, kumi::reverse(kumi::tuple {args...}));
}

template<typename F, typename... Args>
using reversed_call_t = decltype(reversed_call(std::declval<F>(), std::declval<Args>()...));

template<typename Internal> struct shuffle_reverse_arguments
{
  Internal internal;

  template<typename... Args>
  auto operator()(Args... args) const noexcept
  requires(matched_shuffle<kumi::element_t<0, reversed_call_t<Internal, Args...>>>)
  {
    return reversed_call(internal, args...);
  }

  template<typename... Args>
  auto operator()(Args... args) const noexcept
  requires(shuffle_user_error<reversed_call_t<Internal, Args...>>)
  {
    auto error = reversed_call(internal, args...);
    static_assert(!shuffle_user_error<decltype(error)>);
    return kumi::tuple {error, eve::index<0>};
  }
};

template<typename NativeSelector>
shuffle_reverse_arguments(NativeSelector) -> shuffle_reverse_arguments<NativeSelector>;

/*
 * make_shuffle_v2 is a part of shuffle_v2 that converts native shuffle selector into
 * a complete shuffle_v2_core
 *
 * It handles the following:
 * * provide correct api to the caller
 * * emulated abi is handled
 * * bundle are shuffled by field
 * * aggregates are split
 * * multi register shuffles are split into shuffles of up to two registers.
 *   (there is more work for this - at the moment only 2 regitsers per output)
 * * extra inputs are removed (shuffle(a, b) => shuffle(b) if only elements
 *   of b are used.
 * * wide logicals are converted to masks
 * * when shuffling two registers, prefers a lexicographically smaller pattern:
 *   uint32x2 x 2 : {2, 0} and {0, 2} are the same shuffle, just registers swapped.
 *                  will produce {0, 2}
 * * converts all types to std::uint<>_t.
 * * ups the group size if the pattern allows it ({2, 3, 0, 1} => {1, 0})
 * * ups the element size if the group size allows it: uint32x2 => uint64x1
 * * smaller than fundamental widths get padded with we_ to fundamental
 * * calls the native selector with (pattern, group_size, wides...);
 */
template<typename NativeSelector>
constexpr auto
make_shuffle_v2(NativeSelector selector)
{
  return shuffle_reverse_arguments {shuffle_v2_driver<NativeSelector> {selector}};
}

}
