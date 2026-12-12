//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#include <eve/utility/product_type.hpp>
#include <eve/module/core.hpp>
#include <type_traits>

namespace udt
{
  //------------------------------------------------------------------------------------------------
  // This test UDT is made to be a placeholder for the worst case scenario where nothing can be
  // added to the type we want to adapt. In practice, yes, we'll instruct people on using proper
  // friend function, make get wrappers, etc... but this protocol must work in all cases, so no
  // cheating.
  //------------------------------------------------------------------------------------------------
  struct grid2d
  {
    int x = +1, y = -1;

    // You're still responsible for your non-SIMD ordering
    friend constexpr auto operator<=>(grid2d,grid2d) = default;
  };

  // Adapt as a structured bindings compatible type for eve::product_type
  template<std::size_t I> constexpr int& get( grid2d& p) noexcept
  {
    if constexpr(I==0) return p.x; else if constexpr(I==1) return p.y;
  }

  template<std::size_t I> constexpr int get( grid2d const& p) noexcept
  {
    if constexpr(I==0) return p.x; else if constexpr(I==1) return p.y;
  }

  // Stream insertion is also on your behalf
  inline std::ostream& operator<<( std::ostream& os, grid2d const& p)
  {
    return os << "[x: " << p.x << " - y: " << p.y << "]";
  }
}

// Opt-in for eve::product_type + adaptation
template<>              struct std::tuple_size<udt::grid2d>         : std::integral_constant<std::size_t, 2> {};
template<std::size_t I> struct std::tuple_element<I,udt::grid2d>    { using type = int; };

namespace udt
{
  //------------------------------------------------------------------------------------------------
  // This test UDT has three members of different types, so that an ordering of more than two
  // elements is checked against an ordering that does not come from kumi
  //------------------------------------------------------------------------------------------------
  struct voxel
  {
    float         x = 0;
    std::int16_t  y = 0;
    std::uint8_t  z = 0;

    friend constexpr auto operator<=>(voxel,voxel) = default;
  };

  template<std::size_t I> constexpr auto& get( voxel& p) noexcept
  {
    if constexpr(I==0) return p.x; else if constexpr(I==1) return p.y; else return p.z;
  }

  template<std::size_t I> constexpr auto get( voxel const& p) noexcept
  {
    if constexpr(I==0) return p.x; else if constexpr(I==1) return p.y; else return p.z;
  }

  inline std::ostream& operator<<( std::ostream& os, voxel const& p)
  {
    return os << "[x: " << p.x << " - y: " << p.y << " - z: " << +p.z << "]";
  }
}

template<>  struct std::tuple_size<udt::voxel>      : std::integral_constant<std::size_t, 3> {};
template<>  struct std::tuple_element<0,udt::voxel> { using type = float;         };
template<>  struct std::tuple_element<1,udt::voxel> { using type = std::int16_t;  };
template<>  struct std::tuple_element<2,udt::voxel> { using type = std::uint8_t;  };

namespace udt
{
  //------------------------------------------------------------------------------------------------
  // This test UDT is made to be a placeholder for easier case where one just inherits from
  // kumi::tuple and adapt its interface
  //------------------------------------------------------------------------------------------------
  struct label_position : kumi::tuple<float, std::uint8_t>
  {
    friend auto&& position(eve::like<label_position> auto&& self) noexcept
    {
      return get<0>(std::forward<decltype(self)>(self));
    }

    friend auto&& label(eve::like<label_position> auto&& self) noexcept
    {
      return get<1>(std::forward<decltype(self)>(self));
    }
  };

  // Stream insertion is also on your behalf
  inline std::ostream& operator<<( std::ostream& os, label_position const& p)
  {
    return os << "'" << label(p) << "'@( " << position(p) << " )";
  }
}

// Opt-in for eve::product_type + adaptation
template<>  struct std::tuple_size<udt::label_position>       : std::integral_constant<std::size_t, 2> {};
template<>  struct std::tuple_element<0,udt::label_position>  { using type = float; };
template<>  struct std::tuple_element<1,udt::label_position>  { using type = std::uint8_t; };

namespace udt
{
  //------------------------------------------------------------------------------------------------
  // This test UDT is made to be a placeholder for easier case where one just inherits from
  // kumi::tuple and adapt its interface
  //------------------------------------------------------------------------------------------------
  struct mixed_values : kumi::tuple<float, std::uint8_t>
  {
    friend auto&& real(eve::like<mixed_values> auto&& self) noexcept
    {
      return get<0>(std::forward<decltype(self)>(self));
    }

    friend auto&& integral(eve::like<mixed_values> auto&& self) noexcept
    {
      return get<1>(std::forward<decltype(self)>(self));
    }
  };

  // Stream insertion is also on your behalf
  inline std::ostream& operator<<( std::ostream& os, mixed_values const& p)
  {
    return os << "'" << real(p) << "'@( " << integral(p) << " )";
  }
}

// Opt-in for eve::product_type + adaptation
template<>  struct std::tuple_size<udt::mixed_values>       : std::integral_constant<std::size_t, 2> {};
template<>  struct std::tuple_element<0,udt::mixed_values>  { using type = float; };
template<>  struct std::tuple_element<1,udt::mixed_values>  { using type = std::uint8_t; };

// opt in for specialized comparisons
// The conversion is required to return the correct logical type which is not necessarily the same as the computed one
// for the product type.
template<> struct eve::comparisons<udt::mixed_values>
{
  template <typename T>
  static constexpr auto equal(T const& a, T const& b) noexcept
  {
    return eve::convert(eve::is_equal(get<0>(a), get<0>(b)), eve::as_element<eve::as_logical_t<T>>{});
  }

  template <typename T>
  static constexpr auto not_equal(T const& a, T const& b) noexcept
  {
    return eve::convert(eve::is_not_equal(get<0>(a), get<0>(b)), eve::as_element<eve::as_logical_t<T>>{});
  }
};
