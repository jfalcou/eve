//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/meta.hpp>
#include <eve/detail/abi.hpp>
#include <eve/detail/function/bit_cast.hpp>
#include <eve/utility/pattern.hpp>

EVE_NAMESPACE::_
{
  //----------------------------------------------------------------------------------------------
  // Handle Zeroing
  template<typename Pack, typename Pattern>
   auto process_zeros( Pack const& v, Pattern p ) noexcept
  {
    constexpr auto sz = width_v<Pack>;
    using type = typename Pack::value_type;

    if constexpr( p.has_zeros() )
    {
      // Turn pattern into 0/~0 then mask
      auto const impl = [=](auto... i)
                        {
                          using i_t = as_integer_t<type,unsigned>;
                          constexpr i_t nz = ~i_t(0), zz = i_t(0);
                          return Pack(bit_cast((p(i,sz) == na_ ? zz : nz),as<type>())...);
                        };

      return v & apply<sz>(impl);
    }
    else
    {
      return v;
    }
  }

  //----------------------------------------------------------------------------------------------
  // Pattern to Index wide conversion
  template<simd_value Wide, shuffle_pattern Pattern>
   auto as_indexes(Pattern const&)
  {
    using i_t = as_integer_t<Wide>;
    constexpr auto c = width_v<Wide>;

    return  eve::_::apply<c>([](auto... I)
    {
      Pattern q;
      return i_t{q(I, c)...};
    });
  }

  //----------------------------------------------------------------------------------------------
  // Index to bytes conversion
  template<typename Pack, typename Shuffler, typename Bytes>
   constexpr auto as_bytes(Shuffler p, as<Bytes> const&) noexcept
  {
    constexpr auto sz = Shuffler::size();
    constexpr auto b  = sizeof(typename Pack::value_type);

    auto bytes = eve::_::apply<Bytes::size()>([&](auto... I)
    {
      return std::index_sequence< (p(I/b,sz) == na_ ? 0xFF : p(I/b,sz)*b+I%b)... >{};
    });

    return apply( [](auto... v) { return Bytes{ std::uint8_t(v)... }; }, bytes);
  }
}
