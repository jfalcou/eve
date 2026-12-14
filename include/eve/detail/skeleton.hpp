//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/value.hpp>
#include <eve/detail/meta.hpp>
#include <eve/deps/kumi.hpp>
#include <eve/traits/element_type.hpp>
#include <eve/traits/as_wide.hpp>
#include <eve/traits/width.hpp>
#include <eve/detail/apply_fp16.hpp>
#include <eve/arch/cpu/as_register.hpp>
#include <type_traits>
#include <algorithm>
#include <utility>

EVE_NAMESPACE::_
{
  // Index-based transform: evaluates f once per index and hands all the results to build.
  template<typename Func, typename Build, std::size_t... I>
  constexpr decltype(auto) transform(Func &&f, Build &&build, std::index_sequence<I...>)
  {
    return EVE_FWD(build)(EVE_FWD(f)(std::integral_constant<std::size_t, I>{})...);
  }

  template<std::size_t N, typename Func, typename Build>
  constexpr decltype(auto) transform(Func &&f, Build &&build)
  {
    return transform(EVE_FWD(f), EVE_FWD(build), std::make_index_sequence<N>{});
  }

  template<typename Type>
  inline constexpr std::size_t replication = 1;

  template<scalar_value Type>
  inline constexpr std::size_t replication<Type> = 0;

  template<typename Type>
  requires( requires { Type::storage_type::replication; } )
  inline constexpr std::size_t replication<Type> = Type::storage_type::replication;

  template<typename Type>
  inline constexpr std::size_t replication_v = replication<Type>;

  template<typename Type>
  requires( !std::same_as<Type, std::remove_cvref_t<Type>> )
  inline constexpr std::size_t replication_v<Type> = replication<std::remove_cvref_t<Type>>;

  template<typename... Ts>
  inline constexpr std::size_t max_replication_v = kumi::_::max(replication_v<Ts>...);

  template<>
  inline constexpr std::size_t max_replication_v<> = 0;

  template<typename... Ts>
  concept has_same_replication = ((replication_v<Ts> == max_replication_v<Ts...> || replication_v<Ts> == 0) && ...);

  // i-th lane of a (possibly aggregated) wide, or the scalar itself (implicitly
  // replicated into every lane). Used only by the lane-wise `map`: a wide indexed
  // this way yields a scalar even when its storage spans several native registers.
  // It is never used by `aggregate`, which maps native registers via `to_register`.
  template<std::size_t I, typename T>
  constexpr auto get_at(T &&t) noexcept
  {
    using V = std::decay_t<T>;
    if constexpr (simd_value<V>) return EVE_FWD(t).get(I);
    else                         return EVE_FWD(t);
  }

  // `t` as a flat tuple of its register slots: an aggregated wide owns its native
  // registers, a scalar is replicated into every one of the `N` slots (the implicit
  // replication rule of replication.hpp), anything else holds a single register.
  // The single place that maps a value onto register slots: the register-wise
  // `aggregate` maps over these tuples and `pack_registers` releases values through it.
  template<std::size_t N, typename T>
  constexpr auto to_register(T &&t) noexcept
  {
    using V = std::decay_t<T>;
    if constexpr (aggregated_abi<V>)    return t.storage().slice_to_expected();
    else if constexpr (scalar_value<V>) return kumi::fill<N>(EVE_FWD(t));
    else                                return kumi::make_tuple(EVE_FWD(t));
  }

  // Checks that a map is valid so that callable that discard this and try another route
  template<typename F, typename... Ts>
  concept supports_mapping =  requires(F func, Ts... ts)
  {
    { func(eve::_::get_at<0>(ts)...) };
  };

  // Result type of widening a per-lane value: a plain wide, or — when the value is a product —
  // one wide per component. Products are routed through `apply_as_wide`, which widens each
  // arithmetic scalar component; every other per-lane value is widened by `as_wide_t`.
  // The product/simple split is a partial specialization so the ill-formed branch for a given
  // `Value` is never instantiated (passing both through `conditional_t` would name it anyway).
  template<typename Value, width_type N, bool = eve::product_type<Value>>
  struct wide_components
  {
    using type = eve::as_wide_t<Value, N>;
  };

  template<typename Value, width_type N>
  struct wide_components<Value, N, true>
  {
    using type = kumi::as_tuple_t<Value, _::apply_as_wide<N>::template type>;
  };

  template<typename Value, width_type N>
  using wide_components_t = typename wide_components<Value, N>::type;

  // Compute a transformed wide type
  template<typename F, typename... Ts>
  struct wide_result;

  template<typename F, typename... Ts>
  requires supports_mapping<F,Ts...>
  struct wide_result<F,Ts...>
  {
    static constexpr std::ptrdiff_t card_v = std::max({eve::width_v<std::decay_t<Ts>>...});
    using value_t                       = decltype(std::declval<F>()(eve::_::get_at<0>(std::declval<Ts>())...));

    // One wide per component: a plain wide, or a tuple of component wides for products.
    using type = _::wide_components_t<value_t, card_v>;
  };

  // Build `Out` from one per-register (or per-lane) value, zipping product components back into one wide each.
  template<typename Out, typename... Bs>
  auto rebuild(Bs const&... bs) noexcept
  {
    if constexpr (eve::product_type<eve::element_type_t<Out>>)
    {
      // Zip the per-lane products into one column per component, then build a wide per column.
      auto const columns = kumi::zip(bs...);
      return kumi::map([&]<typename C>(C const& col)
      {
        using comp_t = kumi::element_t<0, C>;
        using wide_t = eve::as_wide_t<comp_t, kumi::size_v<C>>;
        return kumi::apply([](auto... v){ return wide_t{v...}; }, col);
      }, columns);
    }
    else return Out{bs...};
  }

  // Apply `f` to the i-th lane of every argument at each position, then rebuild the wide.
  // Lane-wise: correct for native and aggregated arguments alike (lanes span the whole
  // storage), the register-wise counterpart for aggregated wides is `aggregate`.
  // One per-lane evaluation per index, rolled into a pack and handed to the rebuild
  // builder - the same tuple free, index-based shape as `transform`.
  template<typename Fn, typename... Ts>
  requires supports_mapping<Fn, Ts...>
  constexpr typename wide_result<Fn, Ts...>::type map(Fn &&f, Ts &&... ts) noexcept
  {
    using w_t = typename wide_result<Fn, Ts...>::type;
    return transform<std::size_t(wide_result<Fn, Ts...>::card_v)>([&](auto I)        { return f(eve::_::get_at<I.value>(ts)...); },
                                                                  [&](auto... lanes) { return rebuild<w_t>(lanes...); });
  }

  // Fallback when arguments cannot be grouped at a common cardinal: apply `f` once per lo/hi half.
  template<typename Func, typename... Ts>
  auto slice_apply(Func f, Ts... ts)
  {
    // Turn every argument into a (lo, hi) pair of slices, or of scalars.
    auto slicer = []<typename T>(T t)
    {
      if constexpr (simd_value<T>) return t.slice();
      else                         return kumi::make_tuple(t,t);
    };

    // Zip the per-argument (lo,hi) pairs and apply `f` once per half-plane.
    auto const [lows, his] = kumi::zip(slicer(ts)...);
    using half_result_t    = decltype(kumi::apply(f, lows));
    using wide_t           = half_result_t::template rescale<(width_v<half_result_t> * 2)>;

    return wide_t { kumi::apply(f, lows), kumi::apply(f, his) };
  }

  // Pack per-register product results into `Wide`, releasing aggregated results and regrouping narrower ones.
  template<typename Wide, std::size_t N, eve::product_type Products>
  auto pack_registers(Products&& inner)
  {
    // Release aggregated per-register results into their native registers.
    auto const flat = kumi::apply([&](auto const&... m)
    {
      return kumi::cat(to_register<N>(m)...);
    }, EVE_FWD(inner));

    using r_t              = kumi::element_t<0, decltype(flat)>;
    using e_t              = typename r_t::value_type;
    constexpr auto per_reg = r_t::size();
    constexpr auto expected_card = expected_width_v<e_t>;

    auto const regs = [&]
    {
      if constexpr (per_reg < expected_card)
      {
        // Re-group narrower per-register results into registers of the expected cardinal.
        using native_t = typename r_t::template rescale<expected_card>;
        return kumi::map([&]<typename W>(W const& w)
        {
          return kumi::apply([](auto... c){ return native_t{c...}; }, w);
        }, kumi::chunks<expected_card / per_reg>(flat));
      }
      else return flat;
    }();

    if constexpr (aggregated_abi<Wide>)
    {
      // Rebuild the aggregated storage from the per-register tuple: kumi::fill
      // yields an array on older kumi generations, tuple on newer ones, so the
      // storage pack is assembled elementwise regardless of the product type.
      auto const pack = []<typename... R>(R&&... r)
      {
        using storage_t = typename Wide::storage_type;
        return storage_t { typename storage_t::storage_type { r... } };
      };
      return kumi::apply(pack, regs);
    }
    else if constexpr (kumi::size_v<decltype(regs)> == 1) return get<0>(regs);
    else                                                  return kumi::apply([](auto... m) { return Wide{m...}; }, regs);
  }

  // Map `f` over the native registers of aggregated arguments, then pack the results.
  // This is the register-wise counterpart of the lane-wise `map`: it applies `f` to
  // each i-th register (or scalar) of the arguments, once per register slot. It
  // requires every argument to share a single replication count (scalars aside) so
  // the register grouping is well-formed; callers facing heterogeneous replications
  // must evaluate `f` per half with `slice_apply` instead.
  template<typename Func, typename... Ts>
  requires( has_same_replication<Ts...> )
  auto aggregate(Func f, Ts... ts)
  {
    constexpr auto N = max_replication_v<Ts...>;

    auto inner = kumi::map(f, to_register<N>(ts)...);

    using r_t     = kumi::element_t<0, std::decay_t<decltype(inner)>>;
    constexpr auto total = r_t::size() * kumi::size_v<std::decay_t<decltype(inner)>>;
    using wide_t  = typename r_t::template rescale<total>;

    return pack_registers<wide_t, N>(inner);
  }
}
