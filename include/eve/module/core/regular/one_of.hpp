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
#include <eve/traits/as_logical.hpp>
#include <eve/module/core/regular/is_equal.hpp>

EVE_NAMESPACE
{
  namespace _
  {
    template<auto... Vs> struct one_of_values
    {};

    //==============================================================================================
    // Default implementation: x is compared against every value in Vs and the results combined.
    //==============================================================================================
    template<typename Values, typename T, typename Enable = void>
    struct one_of_impl
    {
      EVE_ABI static constexpr as_logical_t<T> apply(T x) noexcept
      {
        return [&]<auto... Vs>(one_of_values<Vs...>)
        {
          if constexpr( sizeof...(Vs) == 0 ) return as_logical_t<T> {false};
          else
          {
            using e_t = element_type_t<T>;
            return (is_equal(x, T {static_cast<e_t>(Vs)}) || ...);
          }
        }(Values {});
      }
    };

    template<auto... Vs>
    struct one_of_fn
    {
      template<eve::arithmetic_value T>
      EVE_ABI constexpr as_logical_t<T> operator()(T x) const noexcept
      {
        return one_of_impl<one_of_values<Vs...>, T>::apply(x);
      }
    };
  }

  //================================================================================================
  //! @addtogroup eve_core_predicates
  //! @{
  //!   @var one_of
  //!   @brief Returns a logical value that is true where the input is equal to any of the
  //!          values given as template parameters.
  //!
  //!   @groupheader{Header file}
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
  //!      template< auto... Vs >
  //!      constexpr auto one_of(arithmetic_value auto x) noexcept;
  //!   }
  //!   @endcode
  //!
  //!   **Parameters**
  //!
  //!     * `x`: [argument](@ref eve::arithmetic_value) to test.
  //!     * `Vs...`: values to compare against.
  //!
  //!   **Return value**
  //!
  //!     A [logical value](@ref eve::logical_value) true on each lane where `x` is equal to at
  //!     least one of the `Vs...` values.
  //!
  //!  @groupheader{Example}
  //!  @godbolt{doc/core/one_of.cpp}
  //================================================================================================
  template<auto... Vs>
  inline constexpr auto one_of = _::one_of_fn<Vs...> {};

  //================================================================================================
  //! @var is_one_of
  //! @brief Alias for eve::one_of.
  //================================================================================================
  template<auto... Vs>
  inline constexpr auto is_one_of = one_of<Vs...>;
  //================================================================================================
  //! @}
  //================================================================================================
}

#if defined(EVE_INCLUDE_X86_HEADER)
#  include <eve/module/core/regular/impl/simd/x86/one_of.hpp>
#endif
