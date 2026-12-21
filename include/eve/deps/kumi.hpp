//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <eve/config.hpp>

#if __has_include(<kumi/kumi.hpp>)
# include <kumi/kumi.hpp>
#else
# if defined(EVE_USE_EXTERNAL_DEPENDENCIES)
#   error "[EVE] External KUMI dependencies requested but none are available"
#   include <kumi/kumi.hpp>
# else
#   include <eve/deps/kumi/kumi.hpp>
# endif
#endif

EVE_NAMESPACE
{
  //================================================================================================
  // Reinject kumi concept & traits in EVE
  //================================================================================================
  using kumi::concepts::product_type;
  using kumi::concepts::sized_product_type;
  using kumi::concepts::sized_product_type_or_more;
  using kumi::concepts::non_empty_product_type;
  using kumi::concepts::empty_product_type;
  using kumi::concepts::homogeneous_product_type;
  using kumi::is_kumi_tuple;
}
