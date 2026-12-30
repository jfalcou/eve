//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include <eve/wide.hpp>

static_assert(eve::wide<float>::size() == eve::expected_width_v<float>);
