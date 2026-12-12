//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/concept/vectorized.hpp>
#include <eve/detail/meta.hpp>
#include <eve/utility/overload.hpp>
#include <eve/utility/product_type.hpp>

EVE_NAMESPACE
{
  namespace _
  {
    // Build kumi::tuple<T, T, ..., T> with N copies of T.
    template<typename T, std::size_t N, typename... Acc>
    struct group_positions_tuple;

    template<typename T, typename... Acc>
    struct group_positions_tuple<T, 0, Acc...>
    {
      using type = kumi::tuple<Acc...>;
    };

    template<typename T, std::size_t N, typename... Acc>
    struct group_positions_tuple
    {
      using type = typename group_positions_tuple<T, N - 1, T, Acc...>::type;
    };
  }
  // TODO DOC is this to be in the use interface ?
  //================================================================================================
  //! @addtogroup eve_core
  //! @{
  //!    @var try_each_group_position
  //!    @brief
  //!    For a given simd_value and a group size returns a tuple of (x::size() / group_size)
  //!    permuatitions for this register such that each group will be in each position
  //!    exactly once.
  //!
  //!    This is useful when one needs to try each element against something.
  //!    Motivational example could be intersection: try each element from one register
  //!    against another.
  //!    Groups allow you to treat N elements as one.
  //!
  //!    We took the idea for the operation from:
  //!    "Faster-Than-Native Alternatives for x86 VP2INTERSECT Instructions"
  //!    by Guillermo Diez-Canas.
  //!    Link: https://arxiv.org/abs/2112.06342
  //!
  //!   **Parameters**
  //!
  //!     * `x` : [argument](@ref eve::simd_value).
  //!     * `lanes_t<N>` : number of elements in group
  //!
  //!    **Return value**
  //!
  //!    kumi::tuple of all results
  //!
  //!  @groupheader{Example}
  //!
  //!  @godbolt{doc/core/try_each_group_position.cpp}
  //!
  //!  @}
  //================================================================================================
  template<typename Options>
  struct try_each_group_position_t : callable<try_each_group_position_t, Options>
  {
    template<simd_value T, std::ptrdiff_t G>
    EVE_ABI constexpr _::group_positions_tuple<T, T::size() / G>::type
    operator()(T x, lanes_t<G> g) const noexcept
    {
      return EVE_DISPATCH_CALL(x, g);
    }

    EVE_CALLABLE_OBJECT(try_each_group_position_t, try_each_group_position_);
  };

  inline constexpr auto try_each_group_position = functor<try_each_group_position_t>;
}

#include <eve/module/core/regular/impl/try_each_group_position.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/regular/impl/simd/x86/try_each_group_position.hpp>
#endif
