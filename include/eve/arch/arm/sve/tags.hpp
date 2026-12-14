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
#include <eve/detail/concepts.hpp>
#include <eve/detail/meta.hpp>

EVE_NAMESPACE
{
  //================================================================================================
  // ABI tags for all ARM bits SIMD registers
  //================================================================================================
  template<std::size_t Width> struct sve_abi_
  {
    static constexpr std::size_t bits             = Width;
    static constexpr std::size_t bytes            = Width/8;
    static constexpr bool        is_wide_logical  = false;
    static constexpr bool        has_defined_logical_tail = true;
  };

  struct arm_sve_128_ : sve_abi_<128> {};
  struct arm_sve_256_ : sve_abi_<256> {};
  struct arm_sve_512_ : sve_abi_<512> {};

  //================================================================================================
  // Dispatching tag for ARM SIMD implementation
  //================================================================================================
  struct sve_     : simd_api<simd_   , spy::sve_>       {  using is_sve = void;  };
  struct sve_vls_ : simd_api<sve_    , spy::fixed_sve_> {  using is_sve = void;  };
  struct sve128_  : simd_api<sve_vls_, spy::fixed_sve_> {  using is_sve = void;  };
  struct sve256_  : simd_api<sve_vls_, spy::fixed_sve_> {  using is_sve = void;  };
  struct sve512_  : simd_api<sve_vls_, spy::fixed_sve_> {  using is_sve = void;  };

  struct sve2_      : simd_api<sve_   , spy::sve2_>     {  using is_sve = void;  };
  struct sve2_128_  : simd_api<sve2_, spy::fixed_sve2_> {  using is_sve = void;  };
  struct sve2_256_  : simd_api<sve2_, spy::fixed_sve2_> {  using is_sve = void;  };
  struct sve2_512_  : simd_api<sve2_, spy::fixed_sve2_> {  using is_sve = void;  };

  //================================================================================================
  // SVE extensions tag objects
  //================================================================================================
  inline constexpr sve_     sve        = {};
  inline constexpr sve_vls_ sve_vls    = {};
  inline constexpr sve128_  sve128     = {};
  inline constexpr sve256_  sve256     = {};
  inline constexpr sve512_  sve512     = {};

  inline constexpr sve2_      sve2     = {};
  inline constexpr sve2_128_  sve2_128 = {};
  inline constexpr sve2_256_  sve2_256 = {};
  inline constexpr sve2_512_  sve2_512 = {};

  //================================================================================================
  // ARM SVE ABI concept
  //================================================================================================
  template<typename T> concept sve_abi = _::one_of<T, arm_sve_128_, arm_sve_256_, arm_sve_512_>;
  template<typename T> concept sve_tag = requires(T) { typename T::is_sve; };

  namespace _
  {
    template<typename T, sve_abi ABI>
    inline constexpr bool use_complete_storage<T, ABI> = ((T::size() * sizeof(typename T::value_type)) >= ABI::bytes);

    template<typename T, sve_abi ABI>
    inline constexpr width_type fundamental_width<T,ABI> = ABI::bytes / sizeof(T);

    template<typename T, sve_abi ABI>
    inline constexpr width_type max_native_width<T,ABI> = ABI::bytes / sizeof(T);
  }
}
