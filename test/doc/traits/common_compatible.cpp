#include <iostream>
#include <eve/traits/common_compatible.hpp>
#include <eve/wide.hpp>

int main()
{
  using float_type      = eve::common_compatible_t<float,float,float>;
  using wide_float_type = eve::common_compatible_t<eve::wide<float>,eve::wide<float>>;
  using mixed_type      = eve::common_compatible_t<int, eve::wide<float>, double>;

  std::cout << std::boolalpha
            << std::is_same<float_type, float>::value                 << "\n"
            << std::is_same<wide_float_type, eve::wide<float>>::value << "\n"
            << std::is_same<mixed_type, eve::wide<float>>::value      << "\n";
}
