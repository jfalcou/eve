//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/utility/as.hpp>
#include <eve/concept/value.hpp>
#include <eve/arch/abi.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/module/core/constant/zero.hpp>
#include <eve/module/core/regular/bit_cast.hpp>
#include <eve/module/core/regular/combine.hpp>
#include <eve/module/core/regular/interleave.hpp>
#include <eve/module/core/regular/shuffle.hpp>
#include <eve/module/core/regular/saturate.hpp>

#include <eve/utility/product_type.hpp>
#include <eve/traits/as_integer.hpp>
#include <eve/traits/as_wide.hpp>
#include <eve/utility/as_element.hpp>

#include <bit>

EVE_NAMESPACE::_
{

template<value In, scalar_value Out>
auto convert_saturated(EVE_REQUIRES(cpu_), In v0, as<Out> tgt) noexcept
{
  if constexpr (floating_value<In> && integral_scalar_value<Out>)
  {
    using e_in = element_type_t<In>;
    constexpr int  d      = std::numeric_limits<Out>::digits;
    constexpr bool exact  = d <= _::flt_digits<e_in>();   // e_in can represent valmin/valmax of Out exactly
    constexpr bool beyond = d >= _::flt_max_exp<e_in>();  // Out's range exceeds e_in's finite range

    if constexpr (beyond)
    {
      // Every finite e_in fits in Out (+/-inf is considered library-UB), so nothing can overflow.
      if constexpr (std::is_signed_v<Out>) return convert(v0, tgt);
      else                                 return convert(max(v0, zero(as(v0))), tgt); // only negatives need clamping
    }
    else
    {
      // Closest e_in values inside Out's range.
      const auto lo = _::valmin_in(tgt, as(v0));
      const auto hi = _::valmax_in(tgt, as(v0));

      if constexpr (exact)
      {
        // Both bounds are exact in e_in: clamp in FP, then convert.
        return convert(min(max(v0, lo), hi), tgt);
      }
      else
      {
        return if_else(v0 > hi, valmax(tgt), convert(max(v0, lo), tgt));
      }
    }
  }
  else
  {
    return convert(saturate(v0, tgt), tgt);
  }
}

//================================================================================================
// tuple<->tuple convert
template <callable_options Options>
struct convert_lambda
{
  Options const& opts;

  template <typename T, typename M>
   constexpr void operator()(T const& in, M *res_m) const noexcept
  {
    *res_m = eve::convert[opts](in, eve::as_element<M>{});
  }
};

template <callable_options O, typename Tgt>
struct maybe_saturated
{
  template <typename T>
   constexpr auto operator()(T const& v) const noexcept
  {
    if constexpr (O::contains(saturated)) return saturate(v, as<Tgt>{});
    else                                   return v;
  }
};

//================================================================================================
// logical<->logical default convert implementation
template<value In, scalar_value Out>
 auto convert_impl(EVE_REQUIRES(cpu_), logical<In> v0, [[maybe_unused]] as<logical<Out>> tgt) noexcept
{
  using out_t = as_wide_t<logical<Out>, width_v<In>>;

  if constexpr( aggregated_abi<In> )
  {
    // If input is aggregated, we can slice and combine without lose of performance
    return out_t {eve::convert(v0.slice(lower_), tgt), eve::convert(v0.slice(upper_), tgt)};
  }
  else
  {
    using s_in_t  = std::make_signed_t<typename logical<In>::bits_type::value_type>;
    using v_int_t = typename logical<In>::bits_type::template rebind<s_in_t, width_v<out_t>>;
    using s_out_t = std::make_signed_t<typename logical<Out>::bits_type>;

    // Just convert the bit and bitcast back to the proper output
    return bit_cast(convert(bit_cast(v0.bits(), as<v_int_t> {}), as<s_out_t> {}), as<out_t> {});
  }
}

//================================================================================================
// wide<->wide convert

//================================================================================================
// wide<->wide default convert implementation
template<typename In, typename Out>
 auto convert_impl(EVE_REQUIRES(cpu_), In v0, as<Out> tgt) noexcept
{
  using out_t = as_wide_t<Out, width_v<In>>;

  if constexpr( aggregated_abi<In> && !emulated_abi<out_t> )
  {
    // If input is aggregated, we can slice and combine without lose of performance
    return out_t {eve::convert(v0.slice(lower_), tgt), eve::convert(v0.slice(upper_), tgt)};
  }
  else
  {
    // prevent map circular calls for FP16
    return apply<width_v<out_t>>([&](auto... I) { return out_t{ convert(v0.get(I), tgt)... }; } );
  }
}

//================================================================================================
// Convert helpers
// large<->small integers via chain
template<integral_simd_value In, integral_scalar_value Out>
 auto convert_integers_chain(In v0, as<Out> tgt) noexcept
{
  using in_t  = element_type_t<In>;
  using out_t = element_type_t<Out>;

  // Convert from large to very small is a chain of downward convert
  if constexpr( sizeof(in_t) / sizeof(out_t) > 2 )
  {
    using s_t    = _::conditional_t<std::is_signed_v<in_t>, signed, unsigned>;
    using next_t = eve::make_integer_t<sizeof(in_t) / 2, s_t>;
    return convert(convert(v0, as<next_t> {}), tgt);
  }
  // Convert from small to very large is a chain of upward convert
  else if constexpr( sizeof(out_t) / sizeof(in_t) > 2 )
  {
    using s_t    = _::conditional_t<std::is_signed_v<in_t>, signed, unsigned>;
    using next_t = eve::make_integer_t<sizeof(in_t) * 2, s_t>;
    return convert(convert(v0, as<next_t> {}), tgt);
  }
  else { return bit_cast(v0, as<wide<Out, In::size()>> {}); }
}

// Convert helpers : large->small integers via a single shuffle
template<integral_scalar_value T, integral_scalar_value U, width_type N>
 auto convert_integers_shuffle(wide<T, N> v, as<U>) noexcept
{
  static_assert((sizeof(T) / sizeof(U) >= 2),
                "[eve::convert] - Shuffle conversion requires ration of 1:2^n between types");

  constexpr auto shuffler = as_pattern {
      [](auto i, auto c)
      {
        // Take one element out of every sizing step + endian support
        constexpr auto factor = sizeof(T) / sizeof(U);
        constexpr auto shift  = (std::endian::native == std::endian::little) ? 0 : (factor - 1);
        std::ptrdiff_t idx    = (i * factor) + shift;
        return (idx < c) ? idx : i;
      }};

  constexpr auto c = N * sizeof(T) / sizeof(U);
  return bit_cast(shuffle(bit_cast(v, as<wide<U, c>> {}), shuffler), as<wide<U, N>> {});
}

template<typename T, width_type N, typename U>
 auto convert_slice(wide<T, N> v, as<U> tgt)
{
  if constexpr( N > 1 )
  {
    auto [l, h] = v.slice();
    return wide<U, N>(convert(l, tgt), convert(h, tgt));
  }
  else return map(convert, v, tgt);
}

struct pieces_t
{
  template < typename T> static inline auto call(T w) noexcept
  {

    if constexpr( std::endian::native == std::endian::little )
    {
      if constexpr( std::is_signed_v<T> ) return eve::interleave(w, (w < 0).mask());
      else return eve::interleave(w, zero(as(w)));
    }
    else
    {
      if constexpr( std::is_signed_v<T> ) return eve::interleave((w < 0).mask(), w);
      else return eve::interleave(zero(as(w)), w);
    }
  }
};

// Convert integer from 2^n -> 2^n+1
template<typename T, width_type N, typename U>
 auto convert_integers_interleave(wide<T, N> v, as<U>)
{
  static_assert((sizeof(U) / sizeof(T) == 2),
                "[eve::convert] - Interleave conversion requires ration of 2:1 between types");

  if constexpr( N == 1 ) { return wide<U, N> {static_cast<U>(v.get(0))}; }
  else
  {
    auto pieces = [](auto w)
    {
      if constexpr( std::endian::native == std::endian::little )
      {
        if constexpr( std::is_signed_v<T> ) return eve::interleave(w, (w < 0).mask());
        else return eve::interleave(w, zero(as(w)));
      }
      else
      {
        if constexpr( std::is_signed_v<T> ) return eve::interleave((w < 0).mask(), w);
        else return eve::interleave(zero(as(w)), w);
      }
    };

    auto [l, h] = pieces(v);
    eve::wide<U, N> that {eve::bit_cast(l, eve::as<eve::wide<U, N / 2>> {}),
                          eve::bit_cast(h, eve::as<eve::wide<U, N / 2>> {})};
    return that;
  }
}
}
