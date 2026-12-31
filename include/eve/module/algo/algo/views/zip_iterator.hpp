//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core.hpp>
#include <eve/module/algo/algo/as_range.hpp>
#include <eve/module/algo/algo/concepts/types_to_consider.hpp>
#include <eve/module/algo/algo/iterator_helpers.hpp>
#include <eve/module/algo/algo/preprocess_range.hpp>

#include <eve/module/algo/algo/views/detail/preprocess_zip_range.hpp>


#include <eve/deps/kumi.hpp>

#include <array>
#include <concepts>
#include <utility>

EVE_ALGO_VIEWS_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_views
  //! @{
  //!    @struct zip_iterator
  //!    @brief  A `relaxed_iterator` on top of multiple `relaxed_iterator`.
  //!            If all of the components are `iterator` they have to have the same width
  //!            and the `zip_iterator` will model `iterator`.
  //!            Should probably never be created directly, use `zip`.
  //!
  //!    **Required header:** `#include <eve/module/algo/algo/views/zip.hpp>`
  //!
  //!    Has a shorthand `eve::views::zip_iterator` in `<eve/views/zip.hpp>`.
  //! @}
  //================================================================================================

  template <typename ...Is> struct zip_iterator;

  namespace _
  {
    template<typename... Is> struct zip_iterator_common;
  }
}

// tuple opt in
namespace std
{
  template<std::size_t idx, typename ...Is>
  struct  tuple_element<idx, eve::algo::views::zip_iterator<Is...>> : tuple_element<idx, kumi::tuple<Is...>>
  {
  };

  template<typename ...Is>
  struct tuple_size<eve::algo::views::zip_iterator<Is...>> : std::tuple_size<kumi::tuple<Is...>>
  {
  };

  template<std::size_t idx, typename ...Is>
  struct tuple_element<idx, eve::algo::views::_::zip_iterator_common<Is...>>
    : tuple_element<idx, kumi::tuple<Is...>>
  {
  };

  template<typename ...Is>
  struct tuple_size<eve::algo::views::_::zip_iterator_common<Is...>>
    : std::tuple_size<kumi::tuple<Is...>>
  {
  };
}

EVE_ALGO_VIEWS_NAMESPACE
{
  namespace _
  {
    // Don't take always aligned if possible.
    // Prefer aligned if available.
    template <typename ...I>
    constexpr std::size_t main_iterator()
    {
      std::array is_aligned        { partially_aligned_iterator<I> ... };
      std::array is_always_aligned { always_aligned_iterator<I> ... };

      std::size_t res = 0;
      bool is_selected_always_aligned = is_always_aligned[0];

      for (std::size_t i = 0; i != is_aligned.size(); ++i) {
        if (is_always_aligned[i]) { continue; }
        if (is_selected_always_aligned) {
          res = i;
          is_selected_always_aligned = false;
        }
        if (is_aligned[i])
        {
          res = i;
          break;
        }
      }

      return res;
    }

    template <typename, typename>
    struct compatible_zip_iterators_impl : std::false_type {};

    template <typename ...Is1, typename ...Is2>
      requires (sizeof...(Is1) == sizeof...(Is2))
    struct compatible_zip_iterators_impl<zip_iterator<Is1...>, zip_iterator<Is2...>>
    {
      static constexpr bool value = (std::equality_comparable_with<Is1, Is2> && ...);
    };

    template <typename Self, typename T>
    auto convert_zipped(Self self, eve::as<T> tgt);
  }

  template <typename T, typename U>
  concept compatible_zip_iterators = _::compatible_zip_iterators_impl<T, U>::value;

  namespace _
  {
    template<typename... Is> struct zip_iterator_common;

    template<typename... Is>
    std::true_type derived_from_zip_iterator_common_impl(zip_iterator_common<Is...> const &);

    std::false_type derived_from_zip_iterator_common_impl(...);

    template<typename U>
    concept derived_from_zip_iterator_common =
        decltype(derived_from_zip_iterator_common_impl(std::declval<U>()))::value;

    template<typename... Is>
    struct zip_iterator_common : operations_with_distance
    {
      using value_type        = kumi::tuple<typename pointer_traits<Is>::value_type...>;
      using tuple_type        = kumi::tuple<Is...>;
      using types_to_consider = kumi::result::cat_t<types_to_consider_for_t<Is>...>;

      static constexpr std::size_t main_iterator_idx = _::main_iterator<Is...>();

      template<std::size_t idx, typename Self>
      requires std::derived_from<std::remove_cvref_t<Self>, zip_iterator_common<Is...>>
      friend decltype(auto) get(Self &&self) { return get<idx>(EVE_FWD(self).storage); }
      // ~tuple opt in

      zip_iterator_common() = default;

      explicit zip_iterator_common(tuple_type const &x) : storage(x) {}

      explicit zip_iterator_common(Is... is) : storage {is...} {}

      template <typename ...I1s>
        requires (std::convertible_to<I1s, Is> && ...)
      zip_iterator_common(zip_iterator<I1s...> x)
      {
        storage = kumi::map([]<typename I1, typename I>(I1 from, I) -> I { return from; },
                            x.storage,
                            storage);
      }

        auto read() const noexcept { return kumi::map(eve::read, storage); }

       void write(value_type v) const noexcept { kumi::for_each(eve::write, v, storage); }

       operator zip_iterator<unaligned_t<Is>...>() const
      {
        return zip_iterator<unaligned_t<Is>...> {
            kumi::map([](auto x) { return eve::unalign(x); }, *this)};
      }

       auto unalign() const noexcept { return zip_iterator<unaligned_t<Is>...>(*this); }

      template<std::derived_from<zip_iterator_common> Self, compatible_zip_iterators<Self> Other>
       friend bool operator==(Self const &x, Other const &y)
      {
        return get<main_iterator_idx>(x) == get<main_iterator_idx>(y);
      }

      template<std::derived_from<zip_iterator_common> Self, compatible_zip_iterators<Self> Other>
       friend auto operator<=>(Self const& x, Other const &y)
      {
        return spaceship_helper(get<main_iterator_idx>(x), get<main_iterator_idx>(y));
      }

      template<std::derived_from<zip_iterator_common> Self>
       friend Self &operator+=(Self &x, std::ptrdiff_t n)
      {
        kumi::for_each([&](auto &m) { m += n; }, x);
        return x;
      }

      template<std::derived_from<zip_iterator_common> Self, compatible_zip_iterators<Self> Other>
       friend std::ptrdiff_t operator-(Self const& x, Other const& y)
      {
        return get<main_iterator_idx>(x) - get<main_iterator_idx>(y);
      }

      // Sentinel/end pair customization. `Self` is not deducible from `*this`, so the
      // concrete self is rebuilt from the common storage; `zip_iterator` sentinels are
      // excluded by the `equality_comparable_with` clause and fall to the inherited
      // `zip_iterator` pair member below instead (no re-entry).
      template<typename Traits,
               std::equality_comparable_with<std::tuple_element_t<0, tuple_type>> S>
       auto preprocess_range(Traits traits, S l) const
      {
        auto self = zip_iterator { this->storage };

        // Here we use 0, zip can be distanced only with first range interface.
        // Main index is for our internal stuff.
        std::ptrdiff_t distance = l - get<0>(self);

        auto map_one_it = [&]<std::size_t idx>(auto f, std::integral_constant<std::size_t, idx>)
        {
          if constexpr (idx == 0) return l;
          else                    return eve::unalign(f) + distance;
        };

        auto real_l =[&]<std::size_t ... idxs>(std::index_sequence<idxs...>) {
          return zip_iterator{ map_one_it(get<idxs>(self), std::integral_constant<std::size_t, idxs>{}) ... };
        }(std::index_sequence_for<Is...>{});

        return eve::algo::preprocess_range(traits, self, real_l);
      }

      // Zip-iterator pair (both ends zip_iterators). Must live in the common base
      // alongside the sentinel member: declaring `preprocess_range` in the derived
      // `zip_iterator` would hide the base members via member-name hiding. Only used
      // for zips that do not model `iterator` (the old primary-template friend); zips
      // of eve iterators go through the default preprocessing so that
      // `_::preprocess_zip_range` does not re-enter this member (infinite recursion).
      template<typename Traits, compatible_zip_iterators<zip_iterator<Is...>> Other>
        requires (!iterator<zip_iterator<Is...>>)
       auto preprocess_range(Traits traits, Other other) const
      {
        auto self = zip_iterator { this->storage };

        auto ranges = kumi::map([](auto f_, auto l_) {
          return as_range(f_, l_);
        }, self, other);

        return _::preprocess_zip_range(traits, ranges);
      }

      template <typename T>
       auto convert(eve::as<T> tgt) const
      {
        return _::convert_zipped(zip_iterator {this->storage}, tgt);
      }

      // store_ has to be in common and not in iterator, because
      // of the model breaking on making `compress_store` an algorithm.
      //
      // it should be fine, zip<pointer...> -> perfectly reasonable to store to.

      template <callable_options O, width_type N>
        requires (writable_simd_compatible_ptr<Is, wide<value_type_t<Is>, N>> && ...)
       void store(O const& opts, wide<value_type, N> v) const noexcept
      {
        using C = rbr::result::fetch_t<condition_key, O>;
        auto cx = opts[condition_key];

        if constexpr (C::has_alternative)
        {
          v = eve::replace_ignored(v, cx, cx.alternative);
          eve::store(v, *this);
        }
        else
        {
          kumi::for_each([&](auto what, auto i) { return eve::store[opts](what, i); },
                         v, storage);
        }
      }

      template <relative_conditional_expr C, width_type N>
       auto store_equivalent(C c, wide<value_type, N> v) const
      {
        static_assert(!C::has_alternative, "not supported, unclear semantics");

        auto self = zip_iterator { this->storage };

        auto recursed = kumi::map([c]( auto v_, auto self_ ) {
          auto [_, v1_, self1_] = eve::store_equivalent(c, v_, self_);
          return kumi::make_tuple(v1_, self1_);
        }, v, self);

        auto self1_tuple = kumi::map([](auto v1_self1) { return kumi::get<1>(v1_self1); }, recursed );

        auto self1 = []<std::size_t ... is>(auto tup, std::index_sequence<is...>)
        { return zip_iterator<std::tuple_element_t<is, decltype(tup)>...> { get<is>(tup) ... }; }
        ( self1_tuple, std::make_index_sequence<std::tuple_size_v<decltype(self1_tuple)>>{} );

        wide<value_type_t<decltype(self1)>, N> v1;
        kumi::for_each([](auto& v1_res, auto v1_self1) { v1_res = get<0>(v1_self1); }, v1, recursed);

        return kumi::make_tuple(c, v1, self1);
      }

      tuple_type storage;
    };
  }

  template <typename ... Is>
  struct zip_iterator : _::zip_iterator_common<Is...>
  {
    using base = _::zip_iterator_common<Is...>;
    using base::base;
  };

  template <iterator I, iterator ... Is>
  struct zip_iterator<I, Is...> : _::zip_iterator_common<I, Is...>
  {
    using base = _::zip_iterator_common<I, Is...>;

    static_assert(((iterator_width_v<I> == iterator_width_v<Is>) && ...));

    using base::base;

    EVE_ABI auto previous_partially_aligned() const
    {
      if constexpr (partially_aligned_iterator<std::tuple_element_t<base::main_iterator_idx, zip_iterator<I, Is...>>>) return *this;
      else
      {
        // None of the iterators are aligned (while not being always aligned).
        // Otherwise we'd have a different main_iterator_idx.

        auto aligned_main     = get<base::main_iterator_idx>(*this).previous_partially_aligned();
        std::ptrdiff_t offset = get<base::main_iterator_idx>(*this) - aligned_main;

        auto map_one = [&]<std::ptrdiff_t idx>(eve::index_t<idx>) {
          if constexpr( idx == base::main_iterator_idx ) return aligned_main;
          else                                           return get<idx>(*this) - offset;
        };

        return [&]<std::size_t... idxs>(std::index_sequence<idxs...>)
        {
          return zip_iterator<decltype(map_one(eve::index<static_cast<std::ptrdiff_t>(idxs)>))...> {
              map_one(eve::index<static_cast<std::ptrdiff_t>(idxs)>)...};
        }
        (std::index_sequence_for<I, Is...> {});
      }
    }

    EVE_ABI auto next_partially_aligned() const
    {
      if constexpr (partially_aligned_iterator<std::tuple_element_t<base::main_iterator_idx, zip_iterator<I, Is...>>>) return *this;
      else
      {
        // None of the iterators are aligned (while not being always aligned).
        // Otherwise we'd have a different main_iterator_idx.

        auto aligned_main     = get<base::main_iterator_idx>(*this).next_partially_aligned();
        std::ptrdiff_t offset = aligned_main - get<base::main_iterator_idx>(*this);

        auto map_one = [&]<std::ptrdiff_t idx>(eve::index_t<idx>) {
          if constexpr( idx == base::main_iterator_idx ) return aligned_main;
          else                                           return get<idx>(*this) + offset;
        };

        return [&]<std::size_t... idxs>(std::index_sequence<idxs...>)
        {
          return zip_iterator<decltype(map_one(eve::index<static_cast<std::ptrdiff_t>(idxs)>))...> {
              map_one(eve::index<static_cast<std::ptrdiff_t>(idxs)>)...};
        }
        (std::index_sequence_for<I, Is...> {});
      }
    }

    static constexpr width_type iterator_width() { return iterator_width_v<I>; }

    template <typename _Width>
    EVE_ABI auto width_cast(_Width N) const
    {
      return zip_iterator<decltype(I{}.width_cast(N)), decltype(Is{}.width_cast(N))...> {
        kumi::map([&](auto x) { return x.width_cast(N); }, *this)
      };
    }

    // zip_iterator is still incomplete here, so the type comes from the base, which is complete.
    using wide_value_type = as_wide_t<typename base::value_type, iterator_width_v<I>>;

    template<callable_options O>
    EVE_ABI auto load(O const& opts, as<wide_value_type>) const
    {
      wide_value_type res;

      using C = rbr::result::fetch_t<condition_key, O>;
      auto c = opts[condition_key];

      if constexpr ( C::has_alternative )
      {
        kumi::for_each([&](auto part_alt, auto i, auto& r) {
            auto new_c = c.map_alternative([&](auto) { return part_alt; });

            r = eve::load[opts][new_c](i, as(r)); }
          , c.alternative, this->storage, res);
      }
      else
      {
        kumi::for_each([&](auto i, auto& r) { r = eve::load[opts](i, as(r)); }
                      , this->storage, res);
      }

      return res;
    }
  };

  template <typename ...Is>
  zip_iterator(kumi::tuple<Is...>) -> zip_iterator<Is...>;

  template <typename ...Is>
  zip_iterator(Is ... ) -> zip_iterator<Is...>;
}  // namespace eve::algo

// tuple opt in
namespace std
{
  // I'm so not sure I'm doing this right
  template< typename ...Is, typename ZipI2, template<class> class TQual, template<class> class UQual >
    requires eve::algo::views::compatible_zip_iterators<eve::algo::views::zip_iterator<Is...>, ZipI2>
  struct basic_common_reference<eve::algo::views::zip_iterator<Is...>, ZipI2, TQual, UQual>
  {
    using type = eve::unaligned_t<ZipI2>;
  };
}
// ~tuple opt in
