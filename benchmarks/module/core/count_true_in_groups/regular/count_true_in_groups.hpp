//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#include <eve/module/core.hpp>

#include <cstddef>
#include <string>
#include <vector>

// Every count moves an output pointer that is written to, like in compress.
// Without it the counts can stay in a simd register and extracting them is not measured.

struct count_each_group
{
  template<typename L, std::ptrdiff_t G>
  auto operator()(eve::top_bits<L> m, eve::lanes_t<G> g) const
  {
    if constexpr( L::size() == G ) return kumi::array<std::ptrdiff_t, 1> {eve::count_true(m)};
    else
    {
      auto [l, h] = m.slice();
      return kumi::cat((*this)(l, g), (*this)(h, g));
    }
  }
};

template<typename T, std::ptrdiff_t G>
void bench_group(eve::lanes_t<G> g)
{
  using l_t = eve::logical<eve::wide<T>>;

  if constexpr( G < l_t::size() )
  {
    constexpr std::size_t cases = 1024;

    auto           data = eve::bench::bernoulli_<T>();
    std::vector<T> out(cases * l_t::size() + 1);

    auto run = [&](std::string const& name, auto op)
    {
      ankerl::nanobench::Bench b;
      b.unit("wide").batch(cases).warmup(100).minEpochIterations(2000).performanceCounters(true);
      b.run(name + " " + eve::bench::typename_<T> + " x " + std::to_string(l_t::size()) + ", G = " + std::to_string(G),
            [&]
            {
              T* o = out.data();
              for( std::size_t i = 0; i != cases; ++i )
              {
                l_t m = eve::load(data.data() + i * l_t::size(), eve::as<l_t> {});
                kumi::for_each([&](std::ptrdiff_t count) { *o = T(i); o += count; }, op(m, g));
              }
              ankerl::nanobench::doNotOptimizeAway(o);
              ankerl::nanobench::doNotOptimizeAway(out.data());
            });
    };

    run("logical        ", eve::count_true_in_groups);
    run("top_bits       ", [](auto m, auto g) { return eve::count_true_in_groups(eve::top_bits {m}, g); });
    run("count_true each", [](auto m, auto g) { return count_each_group {}(eve::top_bits {m}, g); });
  }
}

int main()
{
  bench_group<EVE_VALUE>(eve::lanes<2>);
  bench_group<EVE_VALUE>(eve::lanes<4>);
  bench_group<EVE_VALUE>(eve::lanes<8>);
}
