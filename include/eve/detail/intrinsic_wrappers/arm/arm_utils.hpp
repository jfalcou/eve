//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/traits/pointer.hpp>

#include <concepts>
#include <cstdint>
#include <type_traits>

EVE_NAMESPACE::_
{
  template <typename Ptr>
  auto arm_ptr_downcast(Ptr ptr) noexcept
  {
    using element_t = std::remove_cvref_t<std::remove_pointer_t<Ptr>>;
#ifdef SPY_SUPPORTS_FP16_TYPE
    if constexpr (std::same_as<element_t, eve::float16_t>)
      return reinterpret_cast<copy_qualifiers_t<__fp16, Ptr>*>(ptr);
    else
#endif
    // plain char is a type of its own, distinct from both int8_t and uint8_t that the NEON
    // intrinsics take: use the one with char's signedness on this target
    if constexpr (std::same_as<element_t, char>)
      return reinterpret_cast<copy_qualifiers_t<std::conditional_t<std::is_signed_v<char>, std::int8_t, std::uint8_t>, Ptr>*>(ptr);
    else
      return ptr;
  }
}
