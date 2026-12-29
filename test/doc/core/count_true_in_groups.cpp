// revision 0
#include <eve/module/core.hpp>
#include <iostream>

int main()
{
  eve::wide<int, 8> x {1, 0, 1, 1, 0, 0, 0, 1};
  auto m = x == 1;

  std::cout << "<- m                                                 = " << m << "\n";

  std::cout << "-> count_true_in_groups(m, lanes<2>)                 = " << eve::count_true_in_groups(m, eve::lanes<2>) << "\n";
  std::cout << "-> count_true_in_groups(m, lanes<4>)                 = " << eve::count_true_in_groups(m, eve::lanes<4>) << "\n";
  std::cout << "-> count_true_in_groups[ignore_first(1)](m, lanes<2>) = " << eve::count_true_in_groups[eve::ignore_first(1)](m, eve::lanes<2>) << "\n";
}
