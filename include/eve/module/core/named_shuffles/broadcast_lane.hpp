//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/module/core/named_shuffles/named_shuffle_utils.hpp>
#include <eve/module/core/regular/shuffle_v2.hpp>

EVE_NAMESPACE
{

//================================================================================================
//! @addtogroup eve_core_named_shuffles
//! @{
//!    @var broadcast_lane
//!    @brief a named shuffle for duplicating the lane across a register.
//!
//!    @note use eve::broadcast or a constructor to create a simd_value from
//!    a scalar value. This is a shuffle, for when the value is in register already.
//!
//!    **Defined in Header**
//!
//!    @code
//!    #include <eve/module/core.hpp>
//!    @endcode
//!
//!    As any named shuffle, allows to pass a group size, to treat multiple elements as one.
//!    Group size has to be 0 < G <= T::size()
//!
//!    @code
//!    template <simd_value T, std::ptrdiff_t G, std::ptrdiff_t I>
//!    T broadcast_lane(T x, eve::lanes_t<G>, eve::index_t<I>);  // (1)
//!
//!    template <simd_value T, std::ptrdiff_t I>
//!    T broadcast_lane(T x, eve::index_t<I>);  // (2)
//!    @endcode
//!
//!   **Parameters**
//!
//!    * x - simd_value to shuffle
//!    * G - (optional) - number of elements to treat as one.
//!    * I - index of the lane to broadcast
//!
//!   (2) calls (1) with G == 1;
//!   (1) broadcasts the group of size G in position I to all register.
//!
//!   **Return value**
//!
//!   shuffled register
//!
//!  @groupheader{Example}
//!
//!  @godbolt{doc/core/named_shuffles/broadcast_lane.cpp}
//================================================================================================
struct broadcast_lane_t
{
  template<simd_value T, std::ptrdiff_t G, std::ptrdiff_t I>
  static constexpr auto pattern(eve::as<T>, eve::lanes_t<G>, eve::index_t<I>)
  {
    static_assert(I < T::size() / G);
    return eve::fix_pattern<T::size() / G>([](int, int) { return I; });
  }

  template<simd_value T, std::ptrdiff_t G, std::ptrdiff_t I>
  static constexpr std::ptrdiff_t level(eve::as<T> tgt, eve::lanes_t<G> g, eve::index_t<I> i)
  {
    const std::size_t    reg_size = sizeof(element_type_t<T>) * T::size();
    const std::ptrdiff_t g_size   = sizeof(element_type_t<T>) * G;

    if constexpr( eve::aggregated_abi<T> )
    {
      if constexpr( G == T::size() / 2 ) return 0;
      using half_t = decltype(T {}.slice(lower_));
      return level(as<half_t> {}, g, i);
    }
    else if constexpr( current_api >= vmx || current_api == simd128 ) return 2;
    else if constexpr( current_api >= sve )
    {
      if( !logical_value<T> ) return g_size > 8 ? 3 : 2;
      if( G == 1 ) return 4;
      if( g_size <= 8 ) return 6;
      return 7;
    }
    else if constexpr( current_api >= neon )
    {
      if( current_api >= asimd ) return 2;
      if( reg_size <= 8 ) return 2;
      return 4;
    }

    // x86

    if (current_api == avx512 && logical_value<T>)
    {
      if (G == 1) return 4;
      return level(_::mask_type(tgt), g, i) + 4;
    }

    // _mm_broadcastb_epi8 and friends
    if (I == 0 && current_api >= avx2 && g_size <= 8) return 2;

    // _mm_unpacklo_epi8(x, x)
    if (I == 0 && g_size == 1 && reg_size == 2) return 2;

    if (reg_size == 64)
    {
      if (g_size >= 16) return 2;
      if (g_size >= 2) return 3;
      return 4;
    }

    if (reg_size == 32)
    {
      if (g_size >= 16) return 2;
      if (current_api == avx) return 4;
      if (g_size >= 8) return 2;
      if (g_size >= 4) return 3;
      if (g_size >= 2 && current_api == avx512) return 3;
      return 4;
    }

    if ( g_size >= 4 ) return 2;
    if ( g_size == 2 && reg_size <= 8 ) return 2;
    if ( current_api >= ssse3 ) return 3;
    return 4;
  }
};

inline constexpr auto broadcast_lane = _::named_shuffle_1<broadcast_lane_t> {};
  //================================================================================================
  //!  @}
  //================================================================================================

}
