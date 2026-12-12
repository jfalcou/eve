//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch/as_register.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/detail/meta.hpp>
#include <eve/module/core/regular/is_equal.hpp>
#include <eve/module/core/regular/logical_or.hpp>

#include <array>
#include <cstdint>
#include <utility>

EVE_NAMESPACE::_
{
  //================================================================================================
  // pshufb uses the 4 low bits of each byte as an index in a 16 bytes table (and zeroes the result
  // when the bit 7 is set). So, for a byte value v, we can test v against a set of values sharing
  // distinct low nibbles by shuffling a table of said values by v and comparing the result to v.
  // Values with the same low nibble need one table each. Values with the bit 7 set can never be
  // produced by pshufb and are tested with a plain comparison.
  //================================================================================================
  template<auto... Vs>
  struct byte_one_of_tables
  {
    static constexpr std::size_t value_count = sizeof...(Vs);

    struct data_type
    {
      std::array<std::array<std::uint8_t, 16>, value_count == 0 ? 1 : value_count> groups;
      std::array<std::uint8_t, value_count>                                        direct;
      std::size_t                                                                 group_count;
      std::size_t                                                                 direct_count;
    };

    static constexpr data_type make() noexcept
    {
      data_type res {};

      for( auto& g : res.groups )
        for( int i = 0; i != 16; ++i ) g[i] = static_cast<std::uint8_t>(0x80 | i);

      std::array<int, 16> used {};

      [[maybe_unused]] auto add = [&](auto v)
      {
        auto b = static_cast<std::uint8_t>(v);

        if( b >= 0x80 ) res.direct[res.direct_count++] = b;
        else
        {
          int const nib = b & 0x0f;
          int const g   = used[nib]++;
          res.groups[g][nib] = b;
          if( g >= static_cast<int>(res.group_count) ) res.group_count = g + 1;
        }
      };

      (add(Vs), ...);

      return res;
    }

    static constexpr data_type data = make();
  };

  //================================================================================================
  // Check if the pshufb based implementation can be used for a given type.
  //================================================================================================
  template<typename T>
  inline constexpr bool use_byte_one_of = false;

  template<typename T, width_type N>
  inline constexpr bool use_byte_one_of<wide<T, N>> = [] {
    if constexpr( sizeof(T) != 1 ) return false;
    else if constexpr( !x86_abi<abi_t<T, N>> ) return false;
    else if constexpr( width_in_bits<T, N> != abi_t<T, N>::bits ) return false;
    else
    {
      constexpr auto bits = abi_t<T, N>::bits;
      if constexpr( bits == 128 ) return current_api >= ssse3;
      else if constexpr( bits == 256 ) return current_api >= avx2;
      else return current_api >= avx512 && abi_t<T, N>::supports_avx512bw;
    }
  }();

  //================================================================================================
  // Byte wise table lookup.
  //================================================================================================
  template<typename T, width_type N>
  EVE_ABI wide<T, N> byte_shuffle(wide<T, N> table, wide<T, N> x) noexcept
  {
    constexpr auto bits = abi_t<T, N>::bits;

    if constexpr( bits == 128 ) return wide<T, N> {_mm_shuffle_epi8(table.storage(), x.storage())};
    else if constexpr( bits == 256 )
      return wide<T, N> {_mm256_shuffle_epi8(table.storage(), x.storage())};
    else return wide<T, N> {_mm512_shuffle_epi8(table.storage(), x.storage())};
  }

  //================================================================================================
  // pshufb based one_of for bytes.
  //================================================================================================
  template<auto... Vs, typename T, width_type N>
  EVE_ABI as_logical_t<wide<T, N>> one_of_bytes(wide<T, N> x) noexcept
  {
    using w_t = wide<T, N>;
    using l_t = as_logical_t<w_t>;

    constexpr auto tables = byte_one_of_tables<Vs...>::data;

    l_t res {false};

    for_<0, 1, tables.group_count>([&](auto g)
    {
      constexpr std::size_t G = decltype(g)::value;
      w_t table {[&](auto i, auto) { return static_cast<T>(tables.groups[G][i % 16]); }};

      res = logical_or(res, is_equal(x, byte_shuffle(table, x)));
    });

    for_<0, 1, tables.direct_count>([&](auto i)
    {
      constexpr std::size_t I = decltype(i)::value;
      res = logical_or(res, is_equal(x, w_t {static_cast<T>(tables.direct[I])}));
    });

    return res;
  }

  template<auto... Vs, typename T, width_type N>
  struct one_of_impl<one_of_values<Vs...>, wide<T, N>, std::enable_if_t<use_byte_one_of<wide<T, N>>>>
  {
    EVE_ABI static as_logical_t<wide<T, N>> apply(wide<T, N> x) noexcept
    {
      return one_of_bytes<Vs...>(x);
    }
  };
}
