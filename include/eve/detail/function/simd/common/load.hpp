//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/as.hpp>
#include <eve/concept/memory.hpp>
#include <eve/detail/abi.hpp>
#include <eve/config.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/detail/meta.hpp>
#include <eve/detail/function/conditional.hpp>
#include <eve/memory/aligned_ptr.hpp>
#include <eve/memory/pointer.hpp>
#include <eve/memory/soa_ptr.hpp>
#include <eve/memory/stack_buffer.hpp>
#include <eve/module/core/regular/bit_cast.hpp>
#include <eve/module/core/regular/if_else.hpp>
#include <eve/module/core/regular/replace.hpp>
#include <eve/module/core/regular/safe.hpp>
#include <eve/module/core/regular/unsafe.hpp>
#include <eve/module/core/regular/unalign.hpp>
#include <eve/traits/wide_value_type.hpp>
#include <eve/traits/as_translation.hpp>
#include <eve/concept/ptr_translation.hpp>
#include <eve/wide.hpp>

#include <iterator>

EVE_NAMESPACE::_
{
  //================================================================================================
  // Load helper
  //================================================================================================
  template<typename Wide, typename Iterator, std::size_t... I>
  Wide piecewise_load_impl(Iterator ptr, as<Wide>, std::index_sequence<I...>) noexcept
  {
    // This shape follows std::copy_n, it is a bit weird.
    // It avoids an increment past the last element.
    return Wide {(I == 0 ? *ptr : *++ptr)...};
  }

  template<typename Wide, typename Iterator>
  Wide piecewise_load(Iterator ptr, as<Wide> tgt) noexcept
  {
    return piecewise_load_impl(ptr, tgt, std::make_index_sequence<Wide::size()> {});
  }

  template<relative_conditional_expr C, typename Wide, typename Iterator>
   auto piecewise_load_cx(C const& cx, Iterator ptr, as<Wide> tgt) noexcept
  {
    if constexpr (C::is_complete)
    {
      if constexpr (C::is_inverted) return piecewise_load(ptr, tgt);
      else                          return _::alternative(cx, Wide {}, tgt);
    }
    else
    {
      std::ptrdiff_t begin = cx.offset(tgt);
      std::ptrdiff_t end = begin + cx.count(tgt);

      Wide res = _::alternative(cx, Wide { }, tgt);

      if (begin != end)
      {
        std::advance(ptr, begin);
        res.set(begin, *ptr);
        for (std::ptrdiff_t i = begin + 1; i < end; ++i)
        {
          ++ptr;
          res.set(i, *ptr);
        }
      }

      return res;
    }
  }

  template<typename Part, typename Pointer> struct aggregate_load_parts
  {
    Pointer ptr;

    template<typename I>
    Part operator()(I) const noexcept
    {
      return load_plain(current_api, ptr + I::value * Part::size(), as<Part> {});
    }
  };

  template<typename Wide, typename Pointer>
  Wide aggregate_load(Pointer ptr, as<Wide>) noexcept
  {
    using storage_t = typename Wide::storage_type;
    using part      = kumi::element_t<0, storage_t>;

    auto part_ptr = reduce_alignment(ptr, lanes<part::size()>);
    auto loader   = aggregate_load_parts<part, decltype(part_ptr)> {part_ptr};
    return storage_t {kumi::generate<kumi::size_v<storage_t>>(loader)};
  }

  template<relative_conditional_expr C, typename Wide>
  Wide replace_alternative(C const& cx, Wide res) noexcept
  {
    if constexpr (C::has_alternative) return replace_ignored(res, cx, cx.alternative);
    else                              return res;
  }

  template<typename T>
  constexpr bool has_masked_load_for = current_api >= sve
                                    || current_api >= rvv
                                    || current_api >= avx512
                                    || (current_api >= avx && sizeof(T) >= 4);

  template<typename T> struct aggregate_load_masked_parts
  {
    T const* p;

    template<typename I, typename Mask>
    auto operator()(I, Mask m) const noexcept
    {
      using part = as_arithmetic_t<Mask>;
      return load_masked(current_api, m, p + I::value * part::size(), as<part> {});
    }

    template<typename I, typename Mask, typename Part>
    Part operator()(I, Mask m, Part alt) const noexcept
    {
      auto const* part_p = p + I::value * Part::size();
      return load_masked_with_alternative(current_api, m, alt, part_p, as<Part> {});
    }
  };

  template<typename Wide>
  Wide load_masked(cpu_, logical<Wide> m, element_type_t<Wide> const* p, as<Wide>) noexcept
    requires aggregated_abi<Wide>
  {
    using storage_t = typename Wide::storage_type;

    auto loader = aggregate_load_masked_parts<element_type_t<Wide>> {p};
    return storage_t {kumi::map_index(loader, m.storage())};
  }

  template<typename Wide>
  Wide load_masked_with_alternative(cpu_,
                                    logical<Wide>               m,
                                    Wide                        alt,
                                    element_type_t<Wide> const* p,
                                    as<Wide>                    tgt) noexcept
  {
    if constexpr (aggregated_abi<Wide>)
    {
      using storage_t = typename Wide::storage_type;

      auto loader = aggregate_load_masked_parts<element_type_t<Wide>> {p};
      return storage_t {kumi::map_index(loader, m.storage(), alt.storage())};
    }
    else
    {
      return if_else(m, load_masked(current_api, m, p, tgt), alt);
    }
  }

  // Implementation of load[ignore](ptr): [ptr + offset, ptr + offset + count) is the loaded subpart.
  // Idea from Robert Clausecker (@clausecker).
  template<bool NeverEmpty, std::ptrdiff_t B>
  wide<std::uint8_t, B> load_windowed(std::uint8_t const* ptr,
                                      std::ptrdiff_t offset,
                                      std::ptrdiff_t count,
                                      lanes_t<B>) noexcept
  {
    using bytes = wide<std::uint8_t, B>;
    constexpr as<bytes> tgt {};

    // buffer needs to be 3 registers to accommodate all possible offsets.
    stack_buffer<bytes, 3> buf;

    if constexpr (!NeverEmpty) ptr = (count == 0) ? buf.ptr().get() + B : ptr;

    auto const* f = ptr + offset;
    auto const* l = f + count;

    auto aligned_f = previous_aligned_address(f, lanes<B>);
    auto aligned_l = previous_aligned_address(l - 1, lanes<B>);

    // Unconditionally copying to the stack.
    call_store(eve::load[unsafe](aligned_f, tgt), buf.ptr() + B);
    call_store(eve::load[unsafe](aligned_l, tgt), buf.ptr() + 2 * B);
    std::uint8_t const* on_stack = buf.ptr().get() + B + (ptr - aligned_f.get());

    // Loading from the page directly is much cheaper compared to waiting for stores to finish.
    // If the result of stores isn't used, the cost of them seems negligible.
    constexpr auto page = platform::min_page_size;
    auto page_offset = ptr - previous_aligned_address(ptr, lanes<page>).get();
    std::uint8_t const* load_from = (page_offset <= page - B) ? ptr : on_stack;

    return eve::load[unsafe](load_from, tgt);
  }

  template<relative_conditional_expr C, _::data_source DS, typename Wide>
  Wide load_ignore_memcpy(C const& cx, DS src, as<Wide> tgt) noexcept
  {
    using e_t = typename pointer_traits<Wide>::value_type;

    Wide that   = _::alternative(cx, Wide {}, tgt);
    auto offset = cx.offset(tgt);
    auto *dst   = (e_t *)(&that.storage());
    std::memcpy((void *)(dst + offset), unalign(src) + offset, sizeof(e_t) * cx.count(tgt));
    return that;
  }

  template<relative_conditional_expr C, _::data_source DS, typename Wide>
  SPY_DISABLE_SANITIZERS Wide load_unsafe_asan(C const& cx, DS src, as<Wide> tgt) noexcept
  {
    auto res = _::alternative(cx, Wide {}, tgt);

    auto offset = cx.offset(tgt);
    auto count  = cx.count(tgt);

    for (std::ptrdiff_t i = offset; i != count + offset; ++i)
      res.set(i, src[i]);

    return res;
  }

  template<callable_options O, typename Wide> struct load_bundle_parts
  {
    O opts;

    template<typename I, typename Src>
    auto operator()(I, Src src) const noexcept
    {
      using part = kumi::element_t<I::value, typename Wide::storage_type>;
      return load[opts](src, as<part> {});
    }

    template<typename I, typename Src, typename Alt>
    auto operator()(I, Src src, Alt alt) const noexcept
    {
      using part = kumi::element_t<I::value, typename Wide::storage_type>;

      auto cx = map_alternative(opts[condition_key], [&](auto) { return alt; });
      return load[opts][cx](src, as<part> {});
    }
  };

  template<typename DS> inline constexpr bool any_aligned_ptr_v = false;

  template<template<typename...> class S, typename... Ptrs>
  inline constexpr bool any_aligned_ptr_v<S<Ptrs...>> = (is_aligned_ptr_v<Ptrs> || ...);

  template<typename Part, typename O, typename C, typename Src, typename Alt>
  Part load_bundle_part(O const& opts, C mask, Src src, Alt alt) noexcept
  {
    // A condition is always present here. Only merge if there are other options to preserve.
    auto part_opts = options {condition_key = mask.else_(alt)};
    if constexpr (O::size() == 1) return load.behavior(current_api, part_opts, src, as<Part> {});
    else                          return load.behavior(current_api, merge_prefer_first(opts, part_opts), src, as<Part> {});
  }

  template<callable_options O, _::data_source DS, typename Wide>
  Wide load_bundle_(O const& opts, DS src, as<Wide>) noexcept
  {
    using C         = rbr::result::fetch_t<condition_key, O>;
    using storage_t = typename Wide::storage_type;

    auto loader = load_bundle_parts<O, Wide> {opts};

    // Fields are loaded directly, without going through the load callable, except on RVV, for never_empty loads
    // from unaligned pointers and for scalar alternatives of mixed bundles, where it generates worse code.
    if constexpr (C::has_alternative)
    {
      auto const& alt = opts[condition_key].alternative;

      constexpr bool mixed_scalar = !simd_value<typename C::alternative_type> && !homogeneous_product_type<storage_t>;
      if constexpr (current_api >= rvv || mixed_scalar || (is_never_empty<C> && !any_aligned_ptr_v<DS>))
      {
        return storage_t {kumi::to_tuple(kumi::map_index(loader, src, alt))};
      }
      else
      {
        auto mask = opts[condition_key].drop_alternative();
        return apply<kumi::size_v<storage_t>>([&]<std::size_t... I>(std::integral_constant<std::size_t, I>...) -> Wide
        {
          return kumi::make_tuple(
              load_bundle_part<kumi::element_t<I, storage_t>>(opts, mask, get<I>(src), get<I>(alt))...);
        });
      }
    }
    else if constexpr (current_api >= rvv)
    {
      return storage_t {kumi::to_tuple(kumi::map_index(loader, src))};
    }
    else
    {
      return apply<kumi::size_v<storage_t>>([&]<std::size_t... I>(std::integral_constant<std::size_t, I>...) -> Wide
      {
        return kumi::make_tuple(load.behavior(current_api, opts, get<I>(src), as<kumi::element_t<I, storage_t>> {})...);
      });
    }
  }

  template<callable_options O, _::data_source DS, typename Wide, typename To>
  Wide load_bit_cast_(O const& opts, DS src, as<Wide> tgt, as<To> to) noexcept
  {
    auto cx  = opts[condition_key];
    auto ptr = ptr_cast<element_type_t<To> const>(src);

    auto new_cx = map_alternative(cx, [&](auto) {
      return bit_cast(_::alternative(cx, Wide {}, tgt), to);
    });

    return bit_cast(load[opts][new_cx](ptr, to), tgt);
  }

  template<callable_options O, _::data_source DS, typename Wide>
  Wide load_logical_(O const& opts, DS src, as<Wide> tgt) noexcept
  {
    using W = as_arithmetic_t<Wide>;

    if constexpr (Wide::abi_type::is_wide_logical)
    {
      return load_bit_cast_(opts, src, tgt, as<W> {});
    }
    else
    {
      auto cx  = opts[condition_key];
      auto ptr = ptr_cast<element_type_t<W> const>(src);
      auto res = to_logical(load[opts][drop_alternative(cx)](ptr, as<W> {}));
      return replace_alternative(cx, res);
    }
  }

  template<relative_conditional_expr C, _::data_source DS, typename Wide>
  Wide load_partial_(C const& cx, DS src, as<Wide> tgt) noexcept
  {
    using T = element_type_t<Wide>;

    constexpr bool           NeverEmpty  = _::is_never_empty<C>;
    constexpr std::ptrdiff_t bytes       = sizeof(T) * Wide::size();

    if constexpr (is_aligned_ptr_v<DS> && pointer_alignment_v<DS> >= bytes)
    {
      if constexpr (NeverEmpty)
      {
        cx.check_not_empty(tgt);
        return replace_alternative(cx, load[unsafe](src, tgt));
      }
      else
      {
        using a_ptr = aligned_ptr<T const, Wide::size()>;

        stack_buffer<Wide> buf;
        a_ptr ptr = (cx.count(tgt) == 0) ? a_ptr {buf.ptr()} : a_ptr {src};
        return replace_alternative(cx, load[unsafe](ptr, tgt));
      }
    }
    else if constexpr (Wide::size() == 1)
    {
      if constexpr (NeverEmpty)
      {
        cx.check_not_empty(tgt);
        return load(src, tgt);
      }
      else
      {
        stack_buffer<Wide> buf;
        T const* ptr = (cx.count(tgt) == 0) ? buf.ptr().get() : unalign(src);
        return replace_alternative(cx, load(ptr, tgt));
      }
    }
    else if constexpr (has_masked_load_for<T>)
    {
      auto m = cx.mask(tgt);
      auto p = unalign(src);

      if constexpr (C::has_alternative)
      {
        auto alt = _::alternative(cx, Wide {}, tgt);
        return load_masked_with_alternative(current_api, m, alt, p, tgt);
      }
      else
      {
        return load_masked(current_api, m, p, tgt);
      }
    }
    else
    {
      auto const* ptr = (std::uint8_t const*)unalign(src);
      auto        res = load_windowed<NeverEmpty>( ptr
                                                  , sizeof(T) * cx.offset(tgt)
                                                  , sizeof(T) * cx.count(tgt)
                                                  , lanes<bytes>
                                                  );
      return replace_alternative(cx, bit_cast(res, tgt));
    }
  }

  /*
   * # All the considerations for load distribution.
   *
   * ## Always empty
   * ignore_all
   *
   * ## Custom loads.
   * Calling the custom overloads for a data source.
   *
   * ## non ptr data sources
   * contiguous iterators - becomes ptr
   * non contiguous iterators - piecewise_load
   *
   * ## Translation.
   * The types that have equivalents (like enums or custom types)
   * are translated immediately.
   *
   * ## Bundles.
   * Distributing bundles we consider always optimal.
   * Ofc there are some checks on ignore but we assume the compiler can
   * merge those in an optimal way.
   *
   * ## Logicals.
   * The wide logicals are immediately casted to the relevant bits types.
   * The non wide logicals: do the alternative mapping themselves
   *                        (we believe that's reasonable).
   *                        Then we load the bits without alternatives.
   *
   * ## Type casting
   * Casting signed integers to unsigned numbers. Keeping floats
   * because compilers do not select appropriate instructions.
   *
   * ## Asan with unsafe mode
   * Custom loop with disable sanitizers
   *
   * ## Asan without unsafe mode or emulated
   * memcpy
   *
   * ## Aligned pointer, with ignore
   * for non-empty - just unsafe load.
   * otherwise cmov for pointer + unsafe load
   *
   * ## wide, len = 1, never empty
   * just load
   *
   * ## wide, len = 1
   * cmov pointer, load
   *
   * ## ignore, mask load supported
   * in the platform specific code - convert ignore to logical.
   * aggregate over the resulting mask if necessary.
   *
   * ## ignore, mask load not supported
   * Do the load windowed.
   *
   * ## Aggregate, no ignore
   * split
   *
   * ## no ignore
   * platform load
   */
  template<callable_options O, _::data_source DS, typename Wide>
  Wide load_(EVE_REQUIRES(cpu_), O const& opts, DS src, as<Wide> tgt) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;
    [[maybe_unused]] auto cx = opts[condition_key];

    constexpr std::size_t bytes = sizeof(element_type_t<Wide>) * Wide::size();

    if constexpr (C::is_complete && !C::is_inverted)
    {
      return _::alternative(cx, Wide {}, tgt);
    }
    else if constexpr (requires { src.load(opts, tgt); })
    {
      return src.load(opts, tgt);
    }
    else if constexpr (std::contiguous_iterator<DS> && !_::scalar_pointer<DS>)
    {
      return load.behavior(cpu_{}, opts, std::to_address(src), tgt);
    }
    else if constexpr (std::input_iterator<DS> && !_::scalar_pointer<DS>)
    {
      return piecewise_load_cx(cx, src, tgt);
    }
    else if constexpr (translatable_ptr<DS>)
    {
      auto new_cx = bit_cast_alternative(cx, as<translate_t<element_type_t<Wide>>> {});
      return bit_cast(load[opts][new_cx](translate_ptr(src), translate(tgt)), tgt);
    }
    else if constexpr (bundle_abi<Wide>)
    {
      return load_bundle_(opts, src, tgt);
    }
    else if constexpr (is_aligned_ptr_v<DS> && pointer_alignment_v<DS> < bytes)
    {
      return load[opts](unalign(src), tgt);
    }
    else if constexpr (is_aligned_ptr_v<DS> && pointer_alignment_v<DS> > bytes)
    {
      return load[opts](reduce_alignment(src, lanes<Wide::size()>), tgt);
    }
    else if constexpr (logical_simd_value<Wide>)
    {
      return load_logical_(opts, src, tgt);
    }
    else if constexpr (std::signed_integral<element_type_t<Wide>>)
    {
      return load_bit_cast_(opts, src, tgt, as<as_uinteger_t<Wide>> {});
    }
    else if constexpr (spy::supports::sanitizers_status && O::contains(unsafe2))
    {
      return load_unsafe_asan(cx, src, tgt);
    }
    else if constexpr (emulated_abi<Wide> || (spy::supports::sanitizers_status && !C::is_complete))
    {
      return load_ignore_memcpy(cx, src, tgt);
    }
    else if constexpr (!C::is_complete)
    {
      return load_partial_(cx, src, tgt);
    }
    else if constexpr (aggregated_abi<Wide>)
    {
      return aggregate_load(src, tgt);
    }
    else
    {
      return load_plain(current_api, src, tgt);
    }
  }
}
