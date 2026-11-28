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
#include <eve/module/algo/algo/iterator_helpers.hpp>
#include <eve/module/algo/algo/views/convert.hpp>


EVE_ALGO_VIEWS_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_views
  //! @{
  //!    @struct iota_with_step_iterator
  //!    @brief An iterator for all values from base to offset.
  //!    Should be created with `iota_with_step` or `iota`.
  //!    Not OK to compare two iterators generated from a different base.
  //!
  //!    **Required header:** `#include <eve/module/algo/algo/views/iota.hpp>`
  //!
  //!    Has a shorthand `eve::views::iota_with_step_iterator` in `<eve/views/iota.hpp>`.
  //! @}
  //================================================================================================

  template <typename T, width_type N>
  struct iota_with_step_iterator : operations_with_distance
  {
    using value_type = T;
    using wv_type    = eve::wide<value_type, N>;

    value_type      base;
    value_type      step;
    std::ptrdiff_t  i;
    wv_type         wide_cur;

    iota_with_step_iterator() = default;

    EVE_ABI iota_with_step_iterator(value_type b,
                                              value_type s,
                                              std::ptrdiff_t i_) :
      base(b),
      step(s),
      i(0)
    {
      wide_cur = wv_type {[&](int j, int) { return j; }};
      wide_cur *= step;
      wide_cur += base;
      operator+=(i_);
    }

    EVE_ABI auto unalign() const noexcept { return *this; }

    iota_with_step_iterator previous_partially_aligned() const { return *this; }
    iota_with_step_iterator next_partially_aligned()     const { return *this; }

    static constexpr width_type iterator_width() { return N; }

    template <width_type _N>
    auto width_cast(lanes_t<_N>) const { return iota_with_step_iterator<T, _N>{base, step, i}; }

    iota_with_step_iterator& operator+=(std::ptrdiff_t n)
    {
      i += n;
      wide_cur += step * n;
      return *this;
    }

    friend std::ptrdiff_t operator-(iota_with_step_iterator x, iota_with_step_iterator y)
    {
      EVE_ASSERT(x.base == y.base, "different base");
      EVE_ASSERT(x.step == y.step, "different step");
      return x.i - y.i;
    }

    bool operator== (iota_with_step_iterator const& x) const
    {
      EVE_ASSERT(base == x.base, "different base");
      EVE_ASSERT(step == x.step, "different step");
      return i ==  x.i;
    }
    auto operator<=>(iota_with_step_iterator const& x) const
    {
      EVE_ASSERT(base == x.base, "different base");
      EVE_ASSERT(step == x.step, "different step");
      return i <=> x.i;
    }

    EVE_ABI T read() const noexcept { return base + T(i) * step; }

    template <typename U>
    EVE_ABI friend auto convert_(eve::_::adl_helper_t const&, eve::cpu_ const&, eve::callable_options auto const&,
                                 iota_with_step_iterator self, eve::as<U> tgt)
    {
      return iota_with_step_iterator<U, N>{
        eve::convert(self.base, tgt),
        eve::convert(self.step, tgt),
        self.i
      };
    }

    template <callable_options O>
    EVE_ABI wv_type load(O const& opts, as<wv_type>) const
    {
      using C = rbr::result::fetch_t<condition_key, O>;

      if constexpr ( !C::has_alternative ) return wide_cur;
      else
      {
        auto c = opts[condition_key];
        return eve::replace_ignored(wide_cur, c, c.alternative);
      }
    }
  };

  //================================================================================================
  //! @addtogroup eve_views
  //! @{
  //!    @var iota_with_step
  //!    @brief A function to generate an `iota` with a step i.e. a general arithmetic sequence.
  //!    To generate an iterator pass T base, T step.
  //!    For a range pass a range size as ptrdiff_t as a 3rd parameter.
  //!
  //!    Example: iota_with_step(0.1, 0.2, 4) is a range [0.1, 0.3, 0.5, 0.7]
  //!
  //!    **Required header:** `#include <eve/module/algo/algo/views/iota.hpp>`
  //!
  //!    Has a shorthand `eve::views::iota_with_step` in `<eve/views/iota.hpp>`.
  //! @}
  //================================================================================================

  struct
  {
    template <typename T>
    EVE_ABI auto operator()(T base, T step) const
    {
      constexpr auto N = eve::expected_width_v<T>;
      return iota_with_step_iterator<T, N>{base, step, 0};
    }

    template <typename T>
    EVE_ABI auto operator()(T base, T step, std::ptrdiff_t size) const
    {
      auto f = operator()(base, step);
      auto l = f + size;
      return eve::algo::as_range(f, l);
    }
  } inline constexpr iota_with_step;

  //================================================================================================
  //! @addtogroup eve_views
  //! @{
  //!    @var iota
  //!    @brief A function to generate an `iota` iterator/view like [0.5, 2.5,  4.5, ...]. \f$(0.5 + 2(n-1))_{n \in \N}\f$
  //!    To generate an iterator base + (n-1) step  pass T base and T step.
  //!    For a range pass a range size as ptrdiff_t as a 2nd parameter.
  //!
  //!    **Required header:** `#include <eve/module/algo/algo/views/iota.hpp>`
  //!
  //!    Has a shorthand `eve::views::iota_with_step` in `<eve/views/iota.hpp>`.
  //! @}
  //================================================================================================

  struct
  {
    template <typename T>
    EVE_ABI auto operator()(T base) const
    {
      return iota_with_step(base, T{1});
    }

    template <typename T>
    EVE_ABI auto operator()(T base, std::ptrdiff_t size) const
    {
      return iota_with_step(base, T{1}, size);
    }
  } inline constexpr iota;
}
