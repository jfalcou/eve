//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/concept/same_lanes.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/module/core/compress/compress_meta.hpp>
#include <eve/module/core/compress/detail/compress_using_bmi.hpp>
#include <eve/module/core/compress/detail/compress_using_masks.hpp>
#include <eve/module/core/compress/detail/compress_using_native.hpp>
#include <eve/module/core/compress/detail/compress_using_switch.hpp>
#include <eve/module/core/constant/zero.hpp>
#include <eve/module/core/regular/bit_cast.hpp>
#include <eve/traits/as_translation.hpp>
#include <eve/traits/overload.hpp>
#include <eve/types/top_bits.hpp>

EVE_NAMESPACE
{
  template<typename Options>
  struct compress_t : callable<compress_t, Options, relative_conditional_option>
  {
    template<simd_value T, logical_simd_value L>
    EVE_ABI compress_result_for<T> operator()(T v, L mask) const noexcept
      requires( same_lanes<T, L> )
    {
      using r_t = compress_result_for<T>;

      auto res = impl(v, mask);

      if constexpr ( std::same_as<decltype(res), r_t> ) return res;
      else static_assert(std::same_as<decltype(res), r_t>, "compress: implementation does not match compress_result_for");
    }

    template<simd_value T, logical_simd_value L>
    EVE_ABI auto impl(T v, L mask) const noexcept
    {
      return kumi::map([](auto chunk)
                       {
                         auto [part, count] = chunk;
                         return kumi::tuple{translate_into(part, as<_::compress_wide_for<T>>{}), count};
                       },
                       EVE_DISPATCH_CALL(v, mask));
    }

    EVE_CALLABLE_OBJECT(compress_t, compress_);
  };

  //================================================================================================
  //! @addtogroup eve_core_compress
  //! @{
  //!    @var compress
  //!    @brief A low level function to compress one simd value based on a mask.
  //!
  //!   **Defined in Header**
  //!
  //!   @code
  //!   #include <eve/module/core.hpp>
  //!   @endcode
  //!
  //!    @note this is very low level function, most likely you are looking for
  //!    eve::compress_copy or eve::compress_store.
  //!
  //!    @note
  //!      * the mask type can be any logical with the same width.
  //!
  //!    Compression in simd is moving selected elements to the front of the simd_value.
  //!    Unfortunately, not for all `simd_value`, not for all platforms that can be done
  //!    efficiently. So the operation splits the input into chunks for which it's possible.
  //!
  //!    The function performs the following steps:
  //!      1) splits the simd_value and mask into chunks, that can be processed in one go.
  //!         This depends on what instructions are available.
  //!      2) Each chunk, gets shuffled in a way that moves selected elements (mask == true) to
  //!         the front. The tail of the resulting value is unspecified.
  //!         [a, b, c, d], (false, true, false, true) -> [b, d, _, _]
  //!      3) For each chunk we also compute how many elements are selected. (in the example - 2).
  //!      4) Both shuffled chunk and a number are put in a `kumi::tuple<simd_value, std::ptrdiff_t>`.
  //!      5) Those chunks are combined together in a `kumi::array`.
  //!
  //!    NOTE: compress doesn't support bundles (wides of product types).
  //!          The reason is that for different types splits into chunks is different,
  //!          and it is quite inefficient to use smaller chunks than necessary.
  //!
  //!   List of people who's work was instrumental for building this:
  //!    - `@aqrit` user on Stack Overflow
  //!    - Peter Cordes
  //!
  //!    Throughout the code of compress there are references to what was taken from where
  //!    as well as explanations.
  //!
  //!   @groupheader{Callable Signatures}
  //!
  //!    @code
  //!    namespace eve
  //!    {
  //!       template <simd_value T, logical_simd_value L>
  //!       auto compress(T x, L m) -> compress_result_for<T>;                  // (1)
  //!
  //!       template <relative_conditional_expr C,
  //!                 simd_value T,
  //!                 logical_simd_value L>
  //!       auto compress[C ignore](T x, L m) -> compress_result_for<T>;       // (2)
  //!    }
  //!    @endcode
  //!
  //!   **Parameters**
  //!
  //!     * x - simd_value to compress
  //!     * m - mask which marks selected elements as true
  //!     * ignore - optional eve::relative_conditional_expr, passed in `[]`.
  //!                Ignored elements are treated as not selected.
  //!
  //!  **Return value**
  //!
  //!    1. eve::compress_result_for: `kumi::array` of compressed chunks, constructed as described
  //!        earlier.
  //!    2. [The operation is performed conditionally](@ref conditional).
  //!
  //!  @groupheader{Example}
  //!
  //!  @godbolt{doc/core/compress/compress.cpp}
  //!
  //================================================================================================
  inline constexpr auto compress = functor<compress_t>;
  //================================================================================================
  //!  @}
  //================================================================================================
}

EVE_NAMESPACE::_
{
  template<typename L> struct compress_bits_to_logical
  {
    template<typename T, width_type N>
    auto operator()(kumi::tuple<wide<T, N>, std::ptrdiff_t> bits_offset)
    {
      auto [bits, offset] = bits_offset;

      eve::as_wide_t<eve::element_type_t<L>, N> r;

      if constexpr( abi_t<T, N>::is_wide_logical ) r = bit_cast(bits, as(r));
      else r = bit_cast(to_logical(bits), as(r));

      return kumi::tuple {r, offset};
    }
  };

  template<callable_options O, simd_value T, logical_simd_value L>
  auto compress_(EVE_REQUIRES(cpu_), O const& opts, T v, L mask) noexcept
  {
    using C   = rbr::result::fetch_t<condition_key, O>;
    using e_t = element_type_t<T>;
    using abi = typename T::abi_type;

    auto c = opts[condition_key];

    constexpr bool use_native = current_api >= avx512 || current_api >= sve || (current_api >= rvv && !emulated_abi<abi>);

    if constexpr( C::is_complete && !C::is_inverted )
    {
      using r_t     = compress_result_for<T>;
      using chunk_t = kumi::element_t<0, r_t>;
      return kumi::fill<kumi::size_v<r_t>>(chunk_t{zero(as<kumi::element_t<0, chunk_t>>{}), 0});
    }
    else if constexpr( std::signed_integral<e_t> )
    {
      return kumi::map([](auto chunk)
                       {
                         auto [part, count] = chunk;
                         return kumi::tuple{bit_cast(part, as<as_wide_t<e_t, decltype(part)::size()>>{}), count};
                       },
                       compress[c](bit_cast(v, as<as_uinteger_t<T>>{}), mask));
    }
    else if constexpr( logical_simd_value<T> ) return kumi::map(compress_bits_to_logical<T>{}, compress[c](v.bits(), mask));
    else if constexpr( use_native ) return compress_using_native[c](v, mask);
    else if constexpr( T::size() >= 4 && x86_supports_bmi_well ) return compress_using_bmi(v, top_bits {mask, c});
    else if constexpr( current_api < ssse3 ) return compress_using_switch[c](v, mask);
    else return compress_using_masks[c](v, mask);
  }
}
