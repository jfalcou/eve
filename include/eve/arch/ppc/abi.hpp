//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch/cpu/abi.hpp>

EVE_NAMESPACE::_
{
  template<typename T, std::ptrdiff_t Cardinal>
  requires (  (spy::simd_instruction_set >= spy::vsx_ || spy::simd_instruction_set >= spy::vmx_)
              && width_in_bits<T,Cardinal> <= 128)
  extern ppc_ hardware_abi_of<T,Cardinal>;

  template<typename T>
  requires( spy::simd_instruction_set >= spy::vmx_ && !(spy::simd_instruction_set >= spy::vsx_)
            && std::same_as<T, double>)
  inline constexpr bool should_emulate_v<T> = true;

  template<typename T>
  requires( std::same_as<T, eve::float16_t> )
  inline constexpr bool should_emulate_v<T> = true;
}
