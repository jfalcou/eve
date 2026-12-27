//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/detail/shuffle_v2/shuffle_v2_fwd.hpp>
#include <eve/module/core/compress/compress_meta.hpp>
#include <eve/module/core/regular/convert.hpp>
#include <eve/module/core/regular/count_true.hpp>
#include <eve/module/core/regular/if_else.hpp>
#include <eve/module/core/regular/logical_and.hpp>
#include <eve/types/top_bits.hpp>

EVE_NAMESPACE::_
{
  template<typename Options>
  struct compress_2_elements_t
      : callable<compress_2_elements_t, Options, relative_conditional_option>
  {
    template<typename T, typename U, width_type N>
    EVE_ABI compress_result_for<wide<T, N>>
    operator()(wide<T, N> v, logical<wide<U, N>> mask) const noexcept
    {
      return EVE_DISPATCH_CALL(v, mask);
    }

    EVE_CALLABLE_OBJECT(compress_2_elements_t, compress_2_elements_);
  };

  inline constexpr auto compress_2_elements = functor<compress_2_elements_t>;

  template<typename T, typename U, width_type N>
  auto
  compress_2_elements_compute_counts(wide<T, N> compressed, top_bits<logical<wide<U, N>>> mask) noexcept
  {
    if constexpr( N > 2 )
    {
      auto [l, h]   = compressed.slice();
      auto [ml, mh] = mask.slice();
      return kumi::cat(compress_2_elements_compute_counts(l, ml),
                       compress_2_elements_compute_counts(h, mh));
    }
    else
    {
      kumi::tuple cur {compressed, count_true(mask)};
      return kumi::array {cur};
    }
  }

  template<callable_options O, typename T, typename U, width_type N>
  auto compress_2_elements_(EVE_REQUIRES(cpu_),
                            O const& opts,
                            wide<T, N> v,
                            logical<wide<U, N>> mask) noexcept
  {
    using C = rbr::result::fetch_t<condition_key, O>;
    static_assert(!C::is_complete || C::is_inverted, "compress_2_elements: ignore_all has to be handled by the caller");

    [[maybe_unused]] auto c = opts[condition_key];

    if constexpr( aggregated_abi<wide<U, N>> && sizeof(U) != sizeof(T) )
    {
      return compress_2_elements[c](v, convert(mask, as<logical<T>> {}));
    }
    else if constexpr( !C::is_complete )
    {
      return compress_2_elements(v, mask && c.mask(as(mask)));
    }
    else if constexpr( sizeof(U) != sizeof(T) )
    {
      return compress_2_elements(v, convert(mask, as<logical<T>> {}));
    }
    else
    {
      auto to_left    = shuffle_v2(v, [](int i, int) { return i % 2 == 0 ? i + 1 : we_; });
      auto compressed = if_else(mask, v, to_left);
      return compress_2_elements_compute_counts(compressed, top_bits {mask});
    }
  }
}
