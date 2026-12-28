//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/detail/overload.hpp>

EVE_NAMESPACE
{
  template<typename Options>
  struct count_true_in_groups_t : callable<count_true_in_groups_t, Options, conditional_no_alternative_option>
  {
    template<logical_simd_value L, std::ptrdiff_t G>
    requires(G > 0 && L::size() % G == 0)
    EVE_ABI kumi::array<std::ptrdiff_t, L::size() / G> operator()(L m, lanes_t<G> g) const noexcept
    {
      return EVE_DISPATCH_CALL(m, g);
    }

    template<logical_simd_value L, std::ptrdiff_t G>
    requires(G > 0 && L::size() % G == 0)
    EVE_ABI kumi::array<std::ptrdiff_t, L::size() / G> operator()(top_bits<L> m, lanes_t<G> g) const noexcept
    {
      return EVE_DISPATCH_CALL(m, g);
    }

    EVE_CALLABLE_OBJECT(count_true_in_groups_t, count_true_in_groups_);
  };

  //================================================================================================
  //! @addtogroup eve_core_reduction
  //! @{
  //!   @var count_true_in_groups
  //!   @brief Computes the number of elements which evaluate to `true` in each group of `G`
  //!          contiguous elements.
  //!
  //!   @groupheader{Header file}
  //!
  //!   @code
  //!   #include <eve/module/core.hpp>
  //!   @endcode
  //!
  //!   @groupheader{Callable Signatures}
  //!
  //!   @code
  //!   namespace eve
  //!   {
  //!      // Regular overloads
  //!      template<logical_simd_value L, std::ptrdiff_t G>
  //!      kumi::array<std::ptrdiff_t, L::size() / G>
  //!      count_true_in_groups(L x, lanes_t<G> g)                                                noexcept; // 1
  //!
  //!      template<logical_simd_value L, std::ptrdiff_t G>
  //!      kumi::array<std::ptrdiff_t, L::size() / G>
  //!      count_true_in_groups(top_bits<L> t, lanes_t<G> g)                                      noexcept; // 1
  //!
  //!      // Lanes masking
  //!      auto count_true_in_groups[conditional_expr auto c](/* any of the above overloads */)   noexcept; // 2
  //!      auto count_true_in_groups[logical_value auto m](/* any of the above overloads */)      noexcept; // 2
  //!   }
  //!   @endcode
  //!
  //!   **Parameters**
  //!
  //!     * `x`: [argument](@ref eve::logical_simd_value).
  //!     * `t`: [top bits](@ref top_bits).
  //!     * `g`: number of elements in a group. Has to divide the number of elements in `x`.
  //!     * `c`: [Conditional expression](@ref eve::conditional_expr) masking the operation.
  //!     * `m`: [Logical value](@ref eve::logical_value) masking the operation.
  //!
  //!   **Return value**
  //!
  //!      1. An array where the element `i` is the number of `true` elements in the group `i`.
  //!      2. The masked version which only counts non-masked true elements.
  //!
  //!   @note with `G == L::size()` the only element is the same as eve::count_true.
  //!
  //!  @groupheader{Example}
  //!
  //!  @godbolt{doc/core/count_true_in_groups.cpp}
  //!
  //================================================================================================
  inline constexpr auto count_true_in_groups = functor<count_true_in_groups_t>;
  //================================================================================================
  //! @}
  //================================================================================================
}

#include <eve/module/core/regular/impl/count_true_in_groups.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/regular/impl/simd/x86/count_true_in_groups.hpp>
#endif

#if defined(EVE_INCLUDE_POWERPC_HEADER)
#  include <eve/module/core/regular/impl/simd/ppc/count_true_in_groups.hpp>
#endif

#if defined(EVE_INCLUDE_WASM_HEADER)
#  include <eve/module/core/regular/impl/simd/wasm/count_true_in_groups.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_NEON_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/neon/count_true_in_groups.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/module/core/regular/impl/simd/arm/sve/count_true_in_groups.hpp>
#endif

#if defined(EVE_INCLUDE_RISCV_HEADER)
#  include <eve/module/core/regular/impl/simd/riscv/count_true_in_groups.hpp>
#endif
