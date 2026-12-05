//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

//==================================================================================================
//! @defgroup eve_utility Utility components
//! @brief  Utility machinery for callables, structured types and type translation
//!
//! This group gathers the low-level utilities used to build **EVE** callables, to adapt
//! user defined structured types and to translate between related scalar types. They are mostly
//! implementation building blocks, but a few of them (`eve::struct_support`, the `eve::like`
//! adaptation machinery) are also meant to be used directly.
//!
//! **Convenience header:** @code{.cpp} #include <eve/utility.hpp> @endcode
//==================================================================================================

#include <eve/utility/overload.hpp>
#include <eve/utility/product_type.hpp>
#include <eve/utility/as_translation.hpp>
#include <eve/utility/as_wides.hpp>
#include <eve/utility/apply_fp16.hpp>
#include <eve/utility/helpers.hpp>
#include <eve/utility/as.hpp>
#include <eve/utility/as_element.hpp>
#include <eve/utility/assert.hpp>
#include <eve/utility/conditional.hpp>
#include <eve/utility/pattern.hpp>
