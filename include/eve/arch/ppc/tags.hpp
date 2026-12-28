//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch/cpu/tags.hpp>
#include <eve/config.hpp>
#include <eve/detail/meta.hpp>

EVE_NAMESPACE
{
  // clang-format off
  //================================================================================================
  // Tag for all PPC SIMD ABI
  //================================================================================================
  struct ppc_
  {
    static constexpr std::size_t bits             = 128;
    static constexpr std::size_t bytes            = 16;
    static constexpr bool        is_wide_logical  = true;
    static constexpr bool        has_defined_logical_tail = true;
  };

  namespace _
  {
    template<typename T>
    inline constexpr bool use_complete_storage<T, ppc_> = ((T::size() * sizeof(typename T::value_type)) >= 16);

    template<typename T>
    inline constexpr width_type max_native_width<T, ppc_> = ppc_::bytes / sizeof(T);

    template<typename T>
    inline constexpr width_type fundamental_width<T, ppc_> = 16 / sizeof(T);
  }

  //================================================================================================
  // Dispatching tag for VSX SIMD implementation
  //================================================================================================
  struct  vsx_2_06_ : simd_api<simd_    , spy::vsx_2_06_> { using is_ppc = void; };
  struct  vsx_2_07_ : simd_api<vsx_2_06_, spy::vsx_2_07_> { using is_ppc = void; };
  struct  vsx_3_00_ : simd_api<vsx_2_07_, spy::vsx_3_00_> { using is_ppc = void; };
  struct  vsx_3_01_ : simd_api<vsx_3_00_, spy::vsx_3_01_> { using is_ppc = void; };

  using vsx_ = vsx_2_06_;

  //================================================================================================
  //  VSX extension tag objects
  //================================================================================================
  inline constexpr vsx_       vsx       = {};
  inline constexpr vsx_2_06_  vsx_2_06  = {};
  inline constexpr vsx_2_07_  vsx_2_07  = {};
  inline constexpr vsx_3_00_  vsx_3_00  = {};
  inline constexpr vsx_3_01_  vsx_3_01  = {};

  // clang-format on
  //================================================================================================
  // PPC ABI concept
  //================================================================================================
  template<typename T> concept ppc_abi = _::one_of<T, ppc_>;
  template<typename T> concept ppc_tag = requires(T) { typename T::is_ppc; };
}
