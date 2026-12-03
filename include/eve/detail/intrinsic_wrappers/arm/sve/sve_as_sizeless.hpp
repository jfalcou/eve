//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/detail/category.hpp>

EVE_NAMESPACE::_
{

/*
 * wide should implicitly always correctly convert to the appropriate type.
 * However there was a clang bug so in a few places we do it explicitly.
 */
template<typename T, width_type N>
auto sve_as_sizeless(wide<T, N> v)
{
  constexpr auto c = categorize<wide<T, N>>();

       if constexpr( match(c, category::float64) ) return svfloat64_t(v);
  else if constexpr( match(c, category::float32) ) return svfloat32_t(v);
  else if constexpr( match(c, category::float16) ) return svfloat16_t(v);
  else if constexpr( match(c, category::int64)   ) return svint64_t(v);
  else if constexpr( match(c, category::uint64)  ) return svuint64_t(v);
  else if constexpr( match(c, category::int32)   ) return svint32_t(v);
  else if constexpr( match(c, category::uint32)  ) return svuint32_t(v);
  else if constexpr( match(c, category::int16)   ) return svint16_t(v);
  else if constexpr( match(c, category::uint16)  ) return svuint16_t(v);
  else if constexpr( match(c, category::int8)    ) return svint8_t(v);
  else if constexpr( match(c, category::uint8)   ) return svuint8_t(v);
}

}
