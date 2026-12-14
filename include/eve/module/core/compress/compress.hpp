//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/arch.hpp>
#include <eve/detail/implementation.hpp>
#include <eve/utility/overload.hpp>

#include <utility>

EVE_NAMESPACE
{
namespace _
{
  // Return type of compress with a given options state, forward-declared for use in compress_t
  // and defined once the implementations are available.
  template<callable_options O, simd_value T, logical_simd_value L> struct compress_result;
}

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
  //!      * FIX-1647: eve::compress doesn't support `wide<tuple>` yet.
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
  //!      4) Both shuffled chunk and a number are put in a `kumi::tuple<simd_value, std::ptrdiff_t>`
  //!         TODO: there is a bug where sometimes it's an `int` and not `std::ptrdiff_t`.
  //!      5) Those chunks are combined together in another tuple.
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
  //!       auto compress(T x, L m);                       // (1)
  //!
  //!       template <relative_conditional_expr C,
  //!                 simd_value T,
  //!                 logical_simd_value L>
  //!       auto compress[C ignore](T x, L m)              // (2)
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
  //!    1. `kumi::tuple<kumi::tuple<simd_value, std::ptrdiff_t>, ...>` - tuple of compressed chunks,
  //!        constructed as described earlier.
  //!    2. [The operation is performed conditionally](@ref conditional).
  //!
  //!  @groupheader{Example}
  //!
  //!  @godbolt{doc/core/compress/compress.cpp}
  //!
  //================================================================================================
  template<typename Options>
  struct compress_t : relative_conditional_callable<compress_t, Options>
  {
    // `options()` comes from the base: naming the complete base here lets clang compute
    // the type without accessing a member of the still-incomplete `compress_t`.
    using opts_t = decltype(std::declval<relative_conditional_callable<compress_t, Options> const&>().options());

    template<simd_value T, logical_simd_value L>
    EVE_ABI constexpr _::compress_result<opts_t, T, L>::type operator()(T v, L mask) const noexcept
    {
      return EVE_DISPATCH_CALL(v, mask);
    }

    template<relative_conditional_expr C, simd_value T, logical_simd_value L>
    EVE_ABI constexpr auto operator()(C c, T v, L mask) const noexcept
      -> decltype(std::declval<compress_t const&>()[c](std::declval<T>(), std::declval<L>()))
    {
      return (*this)[c](v, mask);
    }

    EVE_CALLABLE_OBJECT(compress_t, compress_);
  };

  inline constexpr auto compress = functor<compress_t>;
  //================================================================================================
  //!  @}
  //================================================================================================
}

#include <eve/module/core/compress/simd/common/compress.hpp>

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/compress/simd/x86/compress.hpp>
#endif

#if defined(EVE_INCLUDE_ARM_SVE_HEADER)
#  include <eve/module/core/compress/simd/arm/sve/compress.hpp>
#endif

#if defined(EVE_INCLUDE_RISCV_HEADER)
#  include <eve/module/core/compress/simd/riscv/compress.hpp>
#endif

EVE_NAMESPACE::_
{
  template<callable_options O, simd_value T, logical_simd_value L>
  struct compress_result
  {
    using type = decltype(compress_t<O>::deferred_call(eve::current_api, O{}, std::declval<T>(), std::declval<L>()));
  };
}
