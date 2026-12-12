#include <iostream>
#include <eve/module/core.hpp>

int main()
{
  eve::wide<std::uint8_t, 16> x {[](auto i, auto) { return static_cast<std::uint8_t>(i % 8); }};

  std::cout << "<- x                  = " << x << '\n'
            << "-> one_of<2, 3, 5>(x) = " << eve::one_of<2, 3, 5>(x) << '\n';
}
