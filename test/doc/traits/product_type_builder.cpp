// revision 0
#include <eve/module/core.hpp>
#include <eve/traits/product_type.hpp>
#include <eve/wide.hpp>
#include <iostream>

// An interval stores its lower bound first
struct interval : eve::struct_support<interval, float, float>
{
  interval() = default;
  interval(float a, float b)
  {
    auto [smaller, larger] = eve::minmax(a, b);
    get<0>(*this)          = smaller;
    get<1>(*this)          = larger;
  }

  friend std::ostream& operator<<(std::ostream& os, interval const& i)
  {
    return os << '[' << get<0>(i) << ", " << get<1>(i) << ']';
  }
};

// The bounds of each lane of a register of intervals are ordered by eve::minmax, as in the
// constructor of interval
template<> struct eve::product_type_builder<interval>
{
  template<typename Storage, typename Part>
  static auto make(eve::as<Storage>, Part const& a, Part const& b) noexcept
  {
    auto [smaller, larger] = eve::minmax(a, b);
    return Storage {smaller, larger};
  }
};

int main()
{
  eve::wide<float>    a([](auto i, auto) { return float(i); });
  eve::wide<float>    b([](auto i, auto c) { return float(c - 1 - i); });
  eve::wide<interval> x(a, b);

  std::cout << "-> a = " << a << "\n";
  std::cout << "-> b = " << b << "\n";
  std::cout << "-> x = " << x << "\n";
}
