//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/config/options.hpp>

#include <string_view>

//==================================================================================================
//! @addtogroup eve_arch
//! @{
//!   @def EVE_ABI_NAMESPACE
//!   @brief Expands to an identifier that is unique to the current compilation configuration.
//!
//!   **Defined in Header**
//!
//!   @code
//!   #include <eve/module/core.hpp>
//!   @endcode
//!
//!   The identifier depends on the instruction sets and **EVE** options used to compile, for example
//!   `abi_O` for `-march=haswell -DNDEBUG`. It is kept short on purpose and is not meant to be read.
//!
//!   **EVE** uses it as the name of an inline namespace, so that multiple versions of the same code,
//!   compiled with different configurations, can be linked into one binary without causing ODR
//!   violations. ODR violations can still come from other namespaces, but **EVE**'s own symbols
//!   mostly shouldn't cause them.
//!
//!   You can choose the name yourself by defining `EVE_ABI_NAMESPACE` before including **EVE**.
//!   If you give the same name to translation units compiled with different options, keeping them
//!   apart is then up to you.
//!
//!   To protect your own code that depends on compilation options in the same way, put it in an
//!   inline namespace named after the same macro:
//!
//!   @code
//!   namespace mylib::inline EVE_ABI_NAMESPACE
//!   {
//!     float sum(float const* data, std::size_t size);
//!   }
//!   @endcode
//! @}
//==================================================================================================
#if defined(EVE_DOXYGEN_INVOKED)
#  define EVE_ABI_NAMESPACE
#elif !defined(EVE_ABI_NAMESPACE)

#  include <eve/config/abi_namespace_impl.hpp>

#endif

//==================================================================================================
//! @addtogroup eve_arch
//! @{
//!   @def EVE_NAMESPACE
//!   @brief `namespace eve::inline EVE_ABI_NAMESPACE`.
//!
//!   **Defined in Header**
//!
//!   @code
//!   #include <eve/module/core.hpp>
//!   @endcode
//! @}
//==================================================================================================
#if defined(EVE_DOXYGEN_INVOKED)
#  define EVE_NAMESPACE namespace eve
#else
#  define EVE_NAMESPACE namespace eve::inline EVE_ABI_NAMESPACE
#endif

#define EVE_ABI_STRING_(x) #x
#define EVE_ABI_STRING(x)  EVE_ABI_STRING_(x)

// Nested namespaces other than eve::_ put the ABI namespace last, so that they can also hold parts
// that are independent of the compilation options.
#if defined(EVE_DOXYGEN_INVOKED)
#  define EVE_ALGO_NAMESPACE         namespace eve::algo
#  define EVE_ALGO_VIEWS_NAMESPACE   namespace eve::algo::views
#  define EVE_VIEWS_NAMESPACE        namespace eve::views
#  define EVE_PLATFORM_NAMESPACE     namespace eve::platform
#  define EVE_EXPERIMENTAL_NAMESPACE namespace eve::experimental
#else
#  define EVE_ALGO_NAMESPACE         namespace eve::algo::inline EVE_ABI_NAMESPACE
#  define EVE_ALGO_VIEWS_NAMESPACE   namespace eve::algo::views::inline EVE_ABI_NAMESPACE
#  define EVE_VIEWS_NAMESPACE        namespace eve::views::inline EVE_ABI_NAMESPACE
#  define EVE_PLATFORM_NAMESPACE     namespace eve::platform::inline EVE_ABI_NAMESPACE
#  define EVE_EXPERIMENTAL_NAMESPACE namespace eve::experimental::inline EVE_ABI_NAMESPACE
#endif

EVE_NAMESPACE
{
  // Name of the ABI namespace for the current compilation options
  inline constexpr std::string_view current_abi_namespace = EVE_ABI_STRING(EVE_ABI_NAMESPACE);
}

// The private `_` namespace, anchored in the ABI namespace *from config on*. Everywhere else it
// is spelled ABI-independently (`namespace eve::_ {}`), and because EVE_ABI_NAMESPACE is injected
// inline into `eve`, that qualified spelling reuses this very namespace whenever it already
// exists. Opening it here guarantees that include order can never split `_` into two namespaces,
// `eve::_` and `eve::abi_D::_`, which would make cross-header references such as
// `eve::_::expected_abi_t` or the `undefined` fallback type order-dependent.
EVE_NAMESPACE::_
{
}

#undef EVE_ABI_STRING
#undef EVE_ABI_STRING_

// Just `namespace eve`, spelled out so that it doesn't read as a forgotten EVE_NAMESPACE: what is
// declared there keeps the same ABI under every set of compilation options.
#define EVE_ABI_INDEPENDENT_NAMESPACE namespace eve
