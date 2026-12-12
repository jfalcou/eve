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
  // The cv-qualifiers of the pointee of `Tgt` are applied onto `Src`.
  template<typename Src, typename Tgt>
  using copy_qualifiers_t = copy_cvref_t<std::remove_pointer_t<std::remove_reference_t<Tgt>>, Src>;
}
