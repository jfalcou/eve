#include <eve/eve.hpp>
#include <iostream>

using wide_ft = eve::wide<float, 4>;

int main()
{
  eve::logical<wide_ft> mask = {true, false, true, true};

  std::cout << "---- simd" << '\n'
            << "<- mask                                  = " << mask << '\n'
            << "<- ignore_last(2)                        = " << eve::ignore_last(2) << '\n'
            << "-> clear_ignore(mask, ignore_last(2))    = " << eve::clear_ignore(mask, eve::ignore_last(2)) << '\n';

  return 0;
}
