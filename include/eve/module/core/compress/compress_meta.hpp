//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/concept/value.hpp>
#include <eve/deps/kumi.hpp>
#include <eve/detail/meta.hpp>
#include <eve/traits/as_wide.hpp>
#include <eve/traits/element_type.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>

EVE_NAMESPACE
{
  //================================================================================================
  //! @addtogroup eve_core_compress
  //! @{
  //================================================================================================

  //================================================================================================
  //!    @brief The most elements of type `T` that eve::compress can process in one chunk.
  //!
  //!   **Defined in Header**
  //!
  //!   @code
  //!   #include <eve/module/core.hpp>
  //!   @endcode
  //!
  //!    How many elements can `eve::compress` process in one chunk
  //!    without having to split the register.
  //!
  //!   @see eve::compress
  //!   @see eve::compress_result_for
  //================================================================================================
  template<scalar_value T>
  constexpr std::ptrdiff_t max_compress_len() noexcept
    requires(!product_type<T>)
  {
    if( current_api >= rvv ) return max_native_width_v<T>;

    if( current_api >= sve )
    {
      std::ptrdiff_t words = max_native_width_v<std::int32_t>;

      if( sizeof(T) == 8 ) return words / 2;
      if( sizeof(T) == 4 ) return words;
      if( sizeof(T) == 2 ) return words / 2;
      return words / 4;
    }

    if( current_api >= avx512 && _::x86_use_zmm ) return sizeof(T) == 8 ? 8 : 16;

    if( current_api >= avx2 )
    {
      if( sizeof(T) == 8 ) return 4;
      if( sizeof(T) >= 2 ) return 8;
      if( _::x86_supports_bmi_well ) return 16;
      return 8;
    }

    if( current_api < ssse3 ) return sizeof(T) == 8 ? 2 : 4;

    if( sizeof(T) == 8 ) return 2;
    if( sizeof(T) == 4 ) return 4;
    return 8;
  }
  //================================================================================================
  //! @}
  //================================================================================================

  namespace _
  {
    template<simd_value T>
    inline constexpr std::ptrdiff_t compress_len_for = std::min(T::size(), max_compress_len<element_type_t<T>>());

    template<simd_value T>
    using compress_wide_for = as_wide_t<element_type_t<T>, compress_len_for<T>>;
  }

  //================================================================================================
  //! @addtogroup eve_core_compress
  //! @{
  //!    @typedef compress_result_for
  //!    @brief The type returned by eve::compress for a simd value of type `T`.
  //!
  //!   **Defined in Header**
  //!
  //!   @code
  //!   #include <eve/module/core.hpp>
  //!   @endcode
  //!
  //!   @see eve::compress
  //! @}
  //================================================================================================
  template<simd_value T>
    requires(!product_type<element_type_t<T>>)
  using compress_result_for =
      kumi::array<kumi::tuple<_::compress_wide_for<T>, std::ptrdiff_t>,
                  T::size() / _::compress_len_for<T>>;
}
