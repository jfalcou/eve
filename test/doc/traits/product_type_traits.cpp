// revision 0
#include <eve/module/core.hpp>
#include <eve/traits/product_type.hpp>
#include <eve/wide.hpp>
#include <iostream>

// One construct orders the bounds of an interval and of each lane of a register of intervals
struct interval : eve::struct_support<interval, float, float>
{
  interval() = default;
  interval(float a, float b) : struct_support {construct(eve::as<tuple_type> {}, a, b)} {}

  template<typename Storage, typename Part>
  static Storage construct(eve::as<Storage>, Part const& a, Part const& b) noexcept
  {
    auto [smaller, larger] = eve::minmax(a, b);
    return Storage {smaller, larger};
  }

  friend std::ostream& operator<<(std::ostream& os, interval const& i)
  {
    return os << '[' << get<0>(i) << ", " << get<1>(i) << ']';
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
