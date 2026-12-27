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
#include <eve/module/core/regular/bit_cast.hpp>
#include <eve/module/core/regular/convert.hpp>
#include <eve/traits/as_wide.hpp>
#include <eve/traits/element_type.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>

EVE_NAMESPACE::_
{
  template<scalar_value T>
  constexpr std::ptrdiff_t max_compress_len_for_scalar() noexcept
  {
    if( current_api >= rvv ) return max_native_width_v<T>;

    if( current_api >= sve )
    {
      return sizeof(T) == 8 ? max_native_width_v<T> : max_native_width_v<std::int32_t>;
    }

    if( current_api >= avx512 && x86_use_zmm ) return sizeof(T) == 8 ? 8 : 16;

    if( current_api >= avx2 )
    {
      if( sizeof(T) == 8 ) return 4;
      if( sizeof(T) >= 2 ) return 8;
      if( x86_supports_bmi_well ) return 16;
      return 8;
    }

    if( current_api < ssse3 ) return sizeof(T) == 8 ? 2 : 4;

    if( sizeof(T) == 8 ) return 2;
    if( sizeof(T) == 4 ) return 4;
    return 8;
  }

  template<simd_value T>
  constexpr std::ptrdiff_t compress_len_for() noexcept
  {
    if( emulated_abi<T> ) return T::size();
    return std::min(T::size(), max_compress_len_for_scalar<element_type_t<T>>());
  }

  template<simd_value T>
  using compress_wide_for = as_wide_t<element_type_t<T>, compress_len_for<T>()>;
}

EVE_NAMESPACE
{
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
                  T::size() / _::compress_len_for<T>()>;
}

EVE_NAMESPACE::_
{
  template<simd_value To>
  struct compress_bit_cast_chunk
  {
    template<simd_value From>
    kumi::tuple<To, std::ptrdiff_t> operator()(kumi::tuple<From, std::ptrdiff_t> chunk) const noexcept
    {
      auto [part, count] = chunk;
      return {bit_cast(part, as<To> {}), count};
    }
  };

  // not a convert: that would change the values of floats
  template<simd_value To>
  struct compress_change_chunk
  {
    template<simd_value From>
    kumi::tuple<To, std::ptrdiff_t> operator()(kumi::tuple<From, std::ptrdiff_t> chunk) const noexcept
    {
      auto [part, count] = chunk;
      auto bits    = bit_cast(part, as<as_uinteger_t<From>> {});
      auto resized = convert(bits, as<as_uinteger_t<element_type_t<To>>> {});
      return {bit_cast(resized, as<To> {}), count};
    }
  };

  template<simd_value T, typename Chunks>
  compress_result_for<T> compress_bit_cast_elements(Chunks chunks, as<T>) noexcept
  {
    return kumi::map(compress_bit_cast_chunk<compress_wide_for<T>> {}, chunks);
  }

  template<simd_value T, typename Chunks>
  compress_result_for<T> compress_change_elements(Chunks chunks, as<T>) noexcept
  {
    return kumi::map(compress_change_chunk<compress_wide_for<T>> {}, chunks);
  }
}
