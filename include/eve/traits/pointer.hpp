//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/detail/traits.hpp>

#include <type_traits>

EVE_NAMESPACE::_
{
  // Copy the cv-qualifiers (const/volatile) of the pointee of `Tgt` onto `Src`.
  template<typename Src, typename Tgt>
  using copy_qualifiers_result_t = std::conditional_t<
    std::is_volatile_v<std::remove_pointer_t<Tgt>>,
    std::add_volatile_t<
      std::conditional_t<std::is_const_v<std::remove_pointer_t<Tgt>>, std::add_const_t<Src>, Src>
    >,
    std::conditional_t<std::is_const_v<std::remove_pointer_t<Tgt>>, std::add_const_t<Src>, Src>
  >;

  template<typename Src, typename Tgt>
  extern undefined<Src, Tgt> copy_qualifiers;

  template<typename Src, typename Tgt>
  requires( std::is_pointer_v<Tgt> )
  extern copy_qualifiers_result_t<Src, Tgt> copy_qualifiers<Src, Tgt>;

  template<typename Src, typename Tgt>
  using copy_qualifiers_t = decltype(copy_qualifiers<Src, Tgt>);
}
