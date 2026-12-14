//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>

EVE_NAMESPACE::_
{
  template<typename Options>
  struct insert_t : eve::callable<insert_t, Options>
  {
    template<typename Wide, typename Val>
     constexpr void operator()(Wide& w, std::size_t idx, Val v) const noexcept
    {
      return EVE_DISPATCH_CALL_NT(translate_ref(w), idx, translate(v));
    }

    EVE_CALLABLE_OBJECT(insert_t, insert_);
  };

  inline constexpr auto insert = functor<insert_t>;

  template<typename Options>
  struct extract_t : eve::callable<extract_t, Options>
  {
    template<typename Wide>
     constexpr element_type_t<Wide> operator()(Wide w, std::size_t idx) const noexcept
    {
      return EVE_DISPATCH_CALL(w, idx);
    }

    EVE_CALLABLE_OBJECT(extract_t, extract_);
  };

  inline constexpr auto extract = functor<extract_t>;
}

#include <eve/detail/function/simd/common/subscript.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/detail/function/simd/x86/subscript.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/detail/function/simd/arm/sve/subscript.hpp>
#endif

#if defined(EVE_INCLUDE_RISCV_HEADER)
#  include <eve/detail/function/simd/riscv/subscript.hpp>
#endif
