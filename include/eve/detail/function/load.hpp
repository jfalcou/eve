//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/module/core/decorator/core.hpp>
#include <eve/detail/overload.hpp>
#include <eve/utility/conditional.hpp>
#include <eve/memory/pointer.hpp>

EVE_NAMESPACE
{
  template<typename Options>
  struct load_t : relative_conditional_advance_callable<load_t, Options, unsafe_option>
  {
    template<_::data_source Ptr>
    EVE_ABI wide_value_type_t<Ptr> operator()(Ptr ptr) const noexcept
    {
      return EVE_DISPATCH_CALL_NT(ptr, as<wide_value_type_t<Ptr>>{});
    }

    template<_::data_source Ptr, width_type N>
    EVE_ABI as_wide_t<value_type_t<Ptr>, N> operator()(Ptr ptr, lanes_t<N>) const noexcept
    {
      return EVE_DISPATCH_CALL_NT(ptr, as<as_wide_t<value_type_t<Ptr>, N>>{});
    }

    template<_::data_source Ptr, arithmetic_simd_value Wide>
    EVE_ABI Wide operator()(Ptr ptr, as<Wide> tgt) const noexcept
      requires std::same_as<value_type_t<Ptr>, element_type_t<Wide>>
    {
      return EVE_DISPATCH_CALL_NT(ptr, tgt);
    }

    template<_::data_source Ptr, logical_simd_value Wide>
    EVE_ABI Wide operator()(Ptr ptr, as<Wide> tgt) const noexcept
      requires (sizeof(value_type_t<Ptr>) == sizeof(element_type_t<Wide>))
    {
      return EVE_DISPATCH_CALL_NT(ptr, tgt);
    }

    EVE_CALLABLE_OBJECT(load_t, load_);
  };

  inline constexpr auto load = functor<load_t>;
}

#include <eve/detail/function/simd/common/load.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/detail/function/simd/x86/load.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/detail/function/simd/ppc/load.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/detail/function/simd/arm/neon/load.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/detail/function/simd/arm/sve/load.hpp>
#endif

#if defined(EVE_INCLUDE_RISCV_HEADER)
#  include <eve/detail/function/simd/riscv/load.hpp>
#endif

#if defined(EVE_INCLUDE_WASM_HEADER)
#  include <eve/detail/function/simd/wasm/load.hpp>
#endif
