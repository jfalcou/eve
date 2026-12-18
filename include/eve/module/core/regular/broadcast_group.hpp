//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/concept/vectorized.hpp>
#include <eve/detail/meta.hpp>
#include <eve/logical.hpp>
#include <eve/traits/as_wide.hpp>
#include <eve/utility/overload.hpp>
#include <eve/utility/pattern.hpp>

#include <algorithm>

EVE_NAMESPACE
{
//================================================================================================
//! @addtogroup eve_core_simd
//! @{
//!   @var broadcast_group
//!   @brief Computes the    TODO
//!
//!   **Defined in Header**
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
//!      template< eve::value T >
//!      T broadcast_group(T x) noexcept;
//!   }
//!   @endcode
//!
//!   **Parameters**
//!
//!     * `x` :  [argument](@ref eve::value).
//!
//!    **Return value**
//!
//!    The value of TODO
//!    is returned.
//!
//!  @groupheader{Example}
//!
//!  TODO
//! @}
//================================================================================================
template<typename Options>
struct broadcast_group_t : callable<broadcast_group_t, Options>
{
  template<simd_value Wide, std::ptrdiff_t Group, std::ptrdiff_t Index, std::ptrdiff_t Width>
  EVE_ABI constexpr as_wide_t<Wide, Width>
  operator()(Wide w, lanes_t<Group> g, index_t<Index> i, lanes_t<Width> sz) const
  requires((Group > 0) && (Group <= std::min(width_v<Wide>, Width)) && (Index >= 0)
           && (Index < width_v<Wide> / Group))
  {
    return EVE_DISPATCH_CALL(w, g, i, sz);
  }

  template<simd_value Wide, std::ptrdiff_t Group, std::ptrdiff_t Index, std::ptrdiff_t Width>
  EVE_ABI constexpr logical<as_wide_t<Wide, Width>>
  operator()(logical<Wide> w, lanes_t<Group> g, index_t<Index> i, lanes_t<Width> sz) const
  requires((Group > 0) && (Group <= std::min(width_v<Wide>, Width)) && (Index >= 0)
           && (Index < width_v<Wide> / Group))
  {
    return EVE_DISPATCH_CALL(w, g, i, sz);
  }

  template<simd_value Wide, std::ptrdiff_t Group, std::ptrdiff_t Index>
  EVE_ABI constexpr Wide
  operator()(Wide w, lanes_t<Group> g, index_t<Index> i) const
  requires((Group > 0) && (Group <= width_v<Wide>) && (Index >= 0)
           && (Index < width_v<Wide> / Group))
  {
    return EVE_DISPATCH_CALL(w, g, i);
  }

  EVE_CALLABLE_OBJECT(broadcast_group_t, broadcast_group_);
};

inline constexpr auto broadcast_group = functor<broadcast_group_t>;
}

#include <eve/module/core/regular/impl/broadcast_group.hpp>
