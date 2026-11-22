//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/deps/kumi.hpp>
#include <eve/traits/as_wide.hpp>
#include <eve/traits/width.hpp>
#include <eve/utility/apply_fp16.hpp>
#include <eve/arch/cpu/as_register.hpp>
#include <type_traits>
#include <algorithm>
#include <utility>

EVE_NAMESPACE::_
{
  // Extract ith element of a wide or propagate the value if non SIMD
  template<typename T> 
  constexpr decltype(auto) get_at(T &&t, std::size_t i) noexcept
  {
    if constexpr(simd_value<std::decay_t<T>>) return EVE_FWD(t).get(i);
    else                                      return EVE_FWD(t);
  }

  // Checks that a map is valid so that callable that discard this and try another route
  template<typename F, typename... Ts>
  concept supports_mapping =  requires(F func, Ts... ts)
  {
    { func(eve::_::get_at(ts, 0)...) };
  };

  // Compute a transformed wide type
  template<typename F, typename... Ts>
  struct wide_result;

  template<typename F, typename... Ts>
  requires supports_mapping<F,Ts...>
  struct wide_result<F,Ts...>
  {
    static constexpr std::ptrdiff_t card_v = std::max({eve::width_v<std::decay_t<Ts>>...});
    using value_t                       = decltype(std::declval<F>()(eve::_::get_at(std::declval<Ts>(), 0)...));

    template<typename S> struct widen : std::type_identity<eve::as_wide_t<S, card_v>> {};

    using type = std::conditional_t< eve::product_type<value_t>
                                    , typename kumi::as_tuple<value_t,widen>::type
                                    , eve::as_wide_t<value_t, card_v>
                                    >;
  };

  template<typename Out, typename... Bs>
  auto rebuild( Bs const&... ps) noexcept
  {
    auto const inside = [&]<typename I>(I)
    {
      return std::tuple_element_t<I::value,Out>(kumi::get<I::value>(ps)...);
    };

    return _::apply<kumi::size<Out>::value>( [&]( auto const&... I)
    {
      Out that;
      ((kumi::get<std::decay_t<decltype(I)>::value>(that) = inside(I)),...);
      return that;
    }
    );
  }

  // MAP skeleton used to emulate SIMD operations
  struct map_
  {
    // Not a lambda as we need force-inlining
    template<typename Func, typename Idx, typename... Ts>
    auto operator()(Func &&fn, Idx i, Ts &&... vs) const noexcept
    {
      return EVE_FWD(fn)(eve::_::get_at(EVE_FWD(vs), i)...);
    }
  };

  template<typename Fn, typename... Ts>
  typename wide_result<Fn, Ts...>::type map(Fn &&f, Ts &&... ts) noexcept
  {
    using w_t = typename wide_result<Fn, Ts...>::type;

    // For a bundle ABI the result lanes are per-member wides, so each lane index maps to a
    // scalar result that has to be gathered back into the per-member registers via `rebuild`.
    // For any other ABI, brace-initialising the result wide directly is enough.
    return apply<width_v<w_t>>([&](auto... I)
    {
      if constexpr (bundle_abi<w_t>) return rebuild<w_t>(map_{}(EVE_FWD(f), I, EVE_FWD(ts)...)...);
      else                           return w_t{map_{}(EVE_FWD(f), I, EVE_FWD(ts)...)...};
    });
  }

  // Apply the function `f` to every `ts` once sliced.
  template<typename Func, typename... Ts>
  auto slice_apply(Func f, Ts... ts)
  {
    // We use this function to turn every parameters into either a pair of slices
    // or a pair of scalar so that the apply later down is more regular
    auto slicer = []<typename T>(T t)
    {
      if constexpr (simd_value<T>) return t.slice();
      else                         return kumi::make_tuple(t,t);
    };

    // zip the per-argument (lo,hi) pairs so `lows`/`his` group the two half-planes:
    // applying `f` to each group computes both half-results, which are then recombined
    // into the full-width result.
    auto const [lows, his] = kumi::zip(slicer(ts)...);
    using half_result_t    = decltype(kumi::apply(f, lows));
    using wide_t           = half_result_t::template rescale<(width_v<half_result_t> * 2)>;

    return wide_t { kumi::apply(f, lows), kumi::apply(f, his) };
  }

  // Aggregate replication count for a given type
  template<typename T>
  constexpr std::ptrdiff_t replication()
  {
    if constexpr (requires { T::storage_type::replication; }) return T::storage_type::replication;
    else if constexpr (scalar_value<T>)                       return 0;
    else                                                      return 1;
  }

  template<typename... Ts>
  constexpr std::ptrdiff_t max_replication()
  {
    return std::max({ replication<Ts>()... });
  }

  // Returns true if all Ts have the same replication count, scalars (replication 0)
  // excluded as they are replicated into every register by `to_registers`.
  template<typename... Ts>
  constexpr bool has_same_replication()
  {
    constexpr auto max_repl = max_replication<Ts...>();
    return ((replication<Ts>() == max_repl || replication<Ts>() == 0) && ...);
  }

  // Turn a scalar or (possibly aggregated) wide into a tuple of per-register wides.
  // Aggregated wides are sliced into their registers; anything else (scalars) is
  // replicated `Count` times (the max replication count) to fill every register slot.
  template<std::ptrdiff_t Count>
  auto to_registers(auto const& v)
  {
    using V = std::decay_t<decltype(v)>;
    if constexpr (aggregated_abi<V>) return v.storage().slice_to_expected();
    else                             return kumi::fill<Count>(v);
  }

  // APPLY step: split a pack of arguments into their per-register native wides
  // (aggregated wides are sliced into their registers, everything else -- scalars --
  // is replicated), then zip-map `f` on each of the `max_repl` registers. Returns the
  // tuple of per-register results, one element per native register.
  template<typename Func, typename... Ts>
  auto aggregate_parts(Func f, Ts... ts)
  {
    // zip every argument's per-register lists so each register-index becomes `f`'s
    // argument group, then apply `f` on each group.
    return kumi::map([&](auto reg){ return kumi::apply(f, reg); },
                     kumi::zip(to_registers<max_replication<Ts...>()>(ts)...));
  }

  // FLATTEN step of the results: flatten a tuple of per-register results in case some
  // of them are still aggregated (a single operation on a half-register may itself
  // yield a full aggregated wide). Every element is turned into its registers (or kept
  // as a singleton) and the whole tuple is concatenated into a flat tuple of registers.
  template<typename... Vs>
  auto aggregate_flatten(kumi::tuple<Vs...> const& results)
  {
    return kumi::apply([&](auto... m)
    {
      auto regs = []<typename V>(V const& v)
      {
        if constexpr (aggregated_abi<V>) return v.storage().slice_to_expected();
        else                             return kumi::make_tuple(v);
      };
      return kumi::cat(regs(m)...);
    }, results);
  }

  // Rebuild the final `Wide` from a flat tuple of per-register results.
  //
  // Per-register results are first re-grouped into registers of the expected
  // cardinal when a single operation produced less lanes than expected (e.g.
  // when converting to a wider element type) and the resulting registers are
  // then wrapped into their final `Wide`: blob storage for aggregated
  // registers, direct construction otherwise.
  template<typename Wide, typename... Rs>
  auto aggregate_rebuild(kumi::tuple<Rs...> const& inner)
  {
    using r_t              = kumi::element_t<0, decltype(inner)>;
    using e_t              = typename r_t::value_type;
    constexpr auto per_reg = r_t::size();
    constexpr auto expected_card = expected_width_v<e_t>;

    if constexpr (per_reg < expected_card)
    {
      // A single operation on a register produced a register narrower than
      // expected (e.g. conversion to a wider element type): re-group the
      // per-register results into registers of the expected cardinal.
      using native_t = typename r_t::template rescale<expected_card>;

      auto regs = kumi::map([&]<typename W>(W const& w)
      {
        return kumi::apply([](auto... c){ return native_t{c...}; }, w);
      }, kumi::chunks<expected_card / per_reg>(inner));

      if constexpr (aggregated_abi<Wide>)                return Wide { typename Wide::storage_type { regs } };
      else if constexpr (kumi::size_v<decltype(regs)> == 1) return kumi::get<0>(regs);
      else                                                return kumi::apply([](auto... m) { return Wide{m...}; }, regs);
    }
    else
    {
      if constexpr (aggregated_abi<Wide>)                return Wide { typename Wide::storage_type { inner } };
      else if constexpr (kumi::size_v<decltype(inner)> == 1) return kumi::get<0>(inner);
      else                                                return kumi::apply([](auto... m) { return Wide{m...}; }, inner);
    }
  }

  // FLATTEN - APPLY - REBUILD skeleton for aggregated registers.
  template<typename Func, typename... Ts>
  auto aggregate(Func f, Ts... ts)
  {
    // Every argument either shares the same replication count or is a scalar that
    // is replicated into every register, so the per-register grouping is trivial:
    // flatten every argument into its per-register wides, apply `f` to each register,
    // flatten the per-register results and rebuild the final wide from that flat
    // register list.
    if constexpr (has_same_replication<Ts...>())
    {
      auto inner  = aggregate_flatten(aggregate_parts(f, ts...));

      using r_t     = kumi::element_t<0, decltype(inner)>;
      constexpr auto total = r_t::size() * kumi::size_v<decltype(inner)>;
      using wide_t  = typename r_t::template rescale<total>;

      return aggregate_rebuild<wide_t>(inner);
    }
    else
    {
      // Arguments with heterogeneous replication counts (e.g. an aggregated logical
      // mask over native branches in if_else) cannot be grouped into per-register
      // arguments at a common cardinal, so fall back to slicing every argument in
      // halves and applying `f` once per slice.
      return slice_apply(f, ts...);
    }
  }
}
