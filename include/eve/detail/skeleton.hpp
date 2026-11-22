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

  // Returns true if all Ts have the same replication count or 0.
  // That is, if all Ts are either scalars or aggregates with the same internal replication count.
  template<typename... Ts>
  constexpr bool has_same_replication()
  {
    constexpr auto max_repl = max_replication<Ts...>();
    return ((( replication<Ts>() == max_repl) || (replication<Ts>() == 0) ) && ...);
  }

  // Turn a scalar or (possibly aggregated) wide into a tuple of per-register wides.
  // Aggregated wides are sliced into their registers; anything else is replicated
  // `Count` times (the max replication count) to fill every register slot.
  template<std::ptrdiff_t Count>
  auto to_registers(auto const& v)
  {
    using V = std::decay_t<decltype(v)>;
    if constexpr (aggregated_abi<V>) return v.storage().slice_to_expected();
    else                             return kumi::fill<Count>(v);
  }

  // Split a pack of arguments into their per-register native wides (aggregated wides
  // are sliced into their registers, everything else -- scalars -- is replicated),
  // then zip-map `f` on each of the `max_repl` registers. Returns the tuple of
  // per-register results, one element per native register.
  template<typename Func, typename... Ts>
  auto aggregate_parts(Func f, Ts... ts)
  {
    // zip every argument's per-register lists so each register-index becomes `f`'s
    // argument group, then apply `f` on each group.
    return kumi::map([&](auto reg){ return kumi::apply(f, reg); },
                     kumi::zip(to_registers<max_replication<Ts...>()>(ts)...));
  }

  // Flatten a tuple of per-register results in case some of them are still aggregated
  // (a single operation on a half-register may itself yield a full aggregated wide).
  // Every element is turned into its registers (or kept as a singleton) and the whole
  // tuple is concatenated into a flat tuple of registers.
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

  // Re-assemble a flat tuple of per-register results into a value that `aggregate` can
  // wrap into the final `Wide`. For a bundle ABI each per-member register is rebuilt
  // from the flattened results; otherwise, results are chunked back up to the expected
  // native cardinal. Returns decltype(auto) to ensure optimal codegen for non-product
  // type outputs.
  template<typename Wide, typename... Vs>
  decltype(auto) aggregate_rewrap(kumi::tuple<Vs...> const& inner)
  {
    using storage_t = typename Wide::storage_type;

    using current_wide    = kumi::element_t<0, decltype(inner)>;
    constexpr auto current_card  = current_wide::size();
    constexpr auto expected_card = expected_width_v<typename current_wide::value_type>;
    using expected_wide   = typename current_wide::template rescale<expected_card>;

    // Bundle (zipped / product-type element) storage is a plain per-member tuple of
    // wides, so each member register has to be reassembled from the flattened results.
    // This is the bundle_ ABI; blobs (aggregated_) and arrays (emulated_) are already
    // in a flat/storage form and take the other path.
    if constexpr (bundle_abi<Wide>)
    {
      return kumi::generate<kumi::size_v<storage_t>>([&]<std::size_t I>(kumi::index_t<I>)
        {
          using inner_wide_t = kumi::element_t<I, storage_t>;
          // Whether we should re-wrap the inner storage into the proper product type.
          if constexpr (aggregated_abi<inner_wide_t> || eve::product_type<kumi::element_t<0, decltype(inner)>>)
          {
            return kumi::apply([&](auto... m){ return inner_wide_t { kumi::get<I>(m.storage())... }; }, inner);
          }
          else
          {
            return kumi::get<I>(inner);
          }
        });
    }
    else if constexpr (current_card < expected_card)
    {
      auto chunks = kumi::map([&]<typename W>(W const& w) -> decltype(auto)
      {
        return kumi::apply([](auto... c){ return expected_wide { c... }; }, w);
      }, kumi::chunks<expected_card / current_card>(inner));

      if constexpr (kumi::size_v<decltype(chunks)> == 1) return expected_wide{ kumi::get<0>(chunks) };
      else                                               return chunks;
    }
    else
    {
      return inner;
    }
  }

  template<typename Func, typename... Ts>
  auto aggregate(Func f, Ts... ts)
  {
    if constexpr (has_same_replication<Ts...>())
    {
      // Apply f per register, then flatten, rewrap and wrap the result into its final wide.
      constexpr auto max_repl = max_replication<Ts...>();

      auto results = aggregate_parts(f, ts...);
      using small_result_t = kumi::element_t<0, decltype(results)>;
      using wide_t = typename small_result_t::template rescale<small_result_t::size() * max_repl>;

      auto inner = aggregate_flatten(results);
      const auto out = aggregate_rewrap<wide_t>(inner);

      if constexpr (emulated_abi<wide_t> && product_type<decltype(out)>)
        return kumi::apply([](auto... m) { return wide_t{m...}; }, out);
      else if constexpr (aggregated_abi<wide_t>)
        return wide_t { typename wide_t::storage_type { out } };
      else
        return out;
    }
    else
    {
      return slice_apply(f, ts...);
    }
  }
}
