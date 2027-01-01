//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <concepts>

EVE_NAMESPACE::_
{
  template<callable_options O, typename T>
  kumi::array<kumi::tuple<int, std::ptrdiff_t>, 1>
  compress_mask_num_(EVE_REQUIRES(vmx_), O const& opts, logical<wide<T, 4>> mask, lanes_t<4> g) noexcept
    requires (sizeof(T) == 4)
  {
    using C = rbr::result::fetch_t<condition_key, O>;

         if constexpr ( C::is_complete && !C::is_inverted ) return {kumi::tuple {0, 0}};
    else if constexpr ( !C::is_complete                   ) return compress_mask_num(mask && opts[condition_key].mask(as(mask)), g);
    else
    {
      using l_t = logical<wide<T, 4>>;
      using bits_type = typename l_t::bits_type;
      using sbits_type = typename bits_type::rebind<std::int32_t, 4>;

      sbits_type sbits = bit_cast(mask.bits(), eve::as<sbits_type>{});

      // last element doesn't participate in the mask
      sbits_type elements_bit{0x11, 0x12, 0x14, 0x10};
      sbits &= elements_bit;

      int desc     = sbits_type{vec_sums(sbits.storage(), sbits_type{0}.storage())}.get(3);
      int num      = desc & 0xf;
      int popcount = desc >> 4;
      return {kumi::tuple {num, popcount}};
    }
  }
}
