//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/utility/overload.hpp>
#include <cstddef>
#include <type_traits>

EVE_NAMESPACE
{
  template<std::size_t Slice>
  struct  slice_t
        : std::integral_constant<std::size_t, Slice>
  {};

  using upper_slice_t = slice_t<1>;
  using lower_slice_t = slice_t<0>;

  //================================================================================================
  //! @addtogroup eve_simd
  //! @{
  //================================================================================================
  //! @brief Tag to select the upper slice of a simd_value
  inline constexpr upper_slice_t const upper_ = {};

  //! @brief Tag to select the lower slice of a simd_value
  inline constexpr lower_slice_t const lower_ = {};
  //================================================================================================
  //! @}
  //================================================================================================

  namespace _
  {
    template<typename Options>
    struct slice_callable_t : callable<slice_callable_t, Options>
    {
      template<typename W> struct result
      {
        using type = typename W::template rescale<(width_v<W> / 2)>;
      };

      template<typename W>
       constexpr std::array<typename result<W>::type,2> operator()(W v) const noexcept
      {
        return EVE_DISPATCH_CALL(v);
      }

      template<typename W, std::size_t Slice>
       constexpr typename result<W>::type operator()(W v, slice_t<Slice> s) const noexcept
      {
        return EVE_DISPATCH_CALL(v, s);
      }

      EVE_CALLABLE_OBJECT(slice_callable_t, slice_);
    };

    inline constexpr auto slice = functor<_::slice_callable_t>;
  }
}

#include <eve/detail/function/simd/common/slice.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/detail/function/simd/x86/slice.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/detail/function/simd/ppc/slice.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/detail/function/simd/arm/neon/slice.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/detail/function/simd/arm/sve/slice.hpp>
#endif

#if defined(EVE_INCLUDE_RISCV_HEADER)
#  include <eve/detail/function/simd/riscv/slice.hpp>
#endif

#if defined(EVE_INCLUDE_WASM_HEADER)
#  include <eve/detail/function/simd/wasm/slice.hpp>
#endif
