//==================================================================================================
/**
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
**/
//==================================================================================================
#include "test.hpp"

#include <eve/module/core.hpp>
#include <eve/traits/product_type.hpp>
#include <eve/wide.hpp>

#include <array>

struct interval : eve::struct_support<interval, float, float>
{
  interval() = default;
  interval(float a, float b) : struct_support {construct(eve::as<tuple_type> {}, a, b)} {}

  template<typename Storage, typename Part>
  static Storage construct(eve::as<Storage>, Part const& a, Part const& b) noexcept
  { return Storage {eve::min(a, b), eve::max(a, b)}; }

  template<typename Storage, typename Part>
  static Storage construct(eve::as<Storage>, Part const& a, Part const& b, Part const& c) noexcept
  { return Storage {eve::min(a, b, c), eve::max(a, b, c)}; }
};

using w_t = eve::wide<interval>;
using f_t = eve::wide<float, eve::width_v<w_t>>;

TTS_CASE("Check that only the constructor of eve::wide from parts calls eve::product_type_traits")
{
  f_t  a([](auto i, auto) { return float(i); });
  f_t  b([](auto i, auto c) { return float(c - 1 - i); });
  auto lo = eve::min(a, b);
  auto hi = eve::max(a, b);

  w_t from_scalars(3.f, 1.f);
  TTS_EQUAL(get<0>(from_scalars), f_t(1.f));
  TTS_EQUAL(get<1>(from_scalars), f_t(3.f));

  w_t from_registers(a, b);
  TTS_EQUAL(get<0>(from_registers), lo);
  TTS_EQUAL(get<1>(from_registers), hi);

  w_t from_storage(w_t::storage_type {b, a});
  TTS_EQUAL(get<0>(from_storage), b);
  TTS_EQUAL(get<1>(from_storage), a);

  w_t assigned;
  assigned = w_t::storage_type {b, a};
  TTS_EQUAL(get<0>(assigned), b);
  TTS_EQUAL(get<1>(assigned), a);
};

TTS_CASE("Check that eve::zip of a product type orders the bounds on scalars and on registers")
{
  f_t a([](auto i, auto) { return float(i); });
  f_t b([](auto i, auto c) { return float(c - 1 - i); });

  auto scalar = eve::zip(eve::as<interval> {}, 3.f, 1.f);
  TTS_EQUAL(get<0>(scalar), 1.f);
  TTS_EQUAL(get<1>(scalar), 3.f);

  auto registers = eve::zip(eve::as<interval> {}, a, b);
  TTS_EQUAL(get<0>(registers), eve::min(a, b));
  TTS_EQUAL(get<1>(registers), eve::max(a, b));
};

struct averaged : eve::struct_support<averaged, std::int32_t, std::int32_t, float>
{
  averaged() = default;
  averaged(std::int32_t a, std::int32_t b)
      : struct_support {construct(eve::as<tuple_type> {}, a, b)}
  {}

  template<typename Storage, typename Part>
  static Storage construct(eve::as<Storage>, Part const& a, Part const& b) noexcept
  {
    eve::as<float> to_float;
    return Storage {a, b, eve::average(eve::convert(a, to_float), eve::convert(b, to_float))};
  }
};

TTS_CASE("Check that construct builds a product type from fewer values than its parts")
{
  using v_t = eve::wide<averaged>;
  using n_t = eve::wide<std::int32_t, eve::width_v<v_t>>;
  using r_t = eve::wide<float, eve::width_v<v_t>>;

  averaged s(3, 6);
  TTS_EQUAL(get<0>(s), 3);
  TTS_EQUAL(get<1>(s), 6);
  TTS_EQUAL(get<2>(s), 4.5f);

  n_t a([](auto i, auto) { return std::int32_t(i); });
  n_t b([](auto i, auto) { return std::int32_t(i + 3); });
  v_t r(a, b);
  TTS_EQUAL(get<0>(r), a);
  TTS_EQUAL(get<1>(r), b);
  TTS_EQUAL(get<2>(r), r_t([](auto i, auto) { return float(i) + 1.5f; }));
};

TTS_CASE("Check that construct builds a product type from more values than its parts")
{
  f_t a([](auto i, auto) { return float(i); });
  f_t b([](auto i, auto c) { return float(c - 1 - i); });
  f_t m(2.5f);

  w_t from_scalars(3.f, 1.f, 5.f);
  TTS_EQUAL(get<0>(from_scalars), f_t(1.f));
  TTS_EQUAL(get<1>(from_scalars), f_t(5.f));

  w_t from_registers(a, b, m);
  TTS_EQUAL(get<0>(from_registers), eve::min(a, b, m));
  TTS_EQUAL(get<1>(from_registers), eve::max(a, b, m));
};

TTS_CASE("Check that reading a lane returns the parts the lane stores")
{
  using v_t = eve::wide<averaged>;
  using n_t = eve::wide<std::int32_t, eve::width_v<v_t>>;

  n_t      a([](auto i, auto) { return std::int32_t(i); });
  n_t      b([](auto i, auto) { return std::int32_t(i + 3); });
  v_t      r(a, b);
  averaged s = r.get(0);
  TTS_EQUAL(get<0>(s), 0);
  TTS_EQUAL(get<1>(s), 3);
  TTS_EQUAL(get<2>(s), 1.5f);

  f_t      x([](auto i, auto) { return float(i); });
  f_t      y([](auto i, auto c) { return float(c - 1 - i); });
  w_t      w(w_t::storage_type {y, x});
  interval v = w.get(0);
  TTS_EQUAL(get<0>(v), y.get(0));
  TTS_EQUAL(get<1>(v), x.get(0));
};

struct swapped : eve::struct_support<swapped, std::int16_t, std::int16_t>
{};

template<> struct eve::product_type_traits<swapped>
{
  template<typename Storage, typename Part>
  static Storage construct(eve::as<Storage>, Part const& a, Part const& b) noexcept
  { return Storage {b, a}; }
};

TTS_CASE("Check that a specialization of eve::product_type_traits replaces the default construct")
{
  using s_t = eve::wide<swapped>;
  using j_t = eve::wide<std::int16_t, eve::width_v<s_t>>;

  j_t a([](auto i, auto) { return std::int16_t(i); });
  j_t b([](auto i, auto c) { return std::int16_t(c - 1 - i); });
  s_t r(a, b);
  TTS_EQUAL(get<0>(r), b);
  TTS_EQUAL(get<1>(r), a);
};

struct frozen : eve::struct_support<frozen, std::int16_t, std::int16_t>
{};

template<> struct eve::product_type_traits<frozen>
{
  template<typename Storage, typename... Parts>
  static auto construct(eve::as<Storage>, Parts const&...) noexcept = delete;
};

using z_t = eve::wide<frozen>;
using i_t = eve::wide<std::int16_t, eve::width_v<z_t>>;

TTS_CASE("Check the operations of eve that store the parts without eve::product_type_traits")
{
  i_t a([](auto i, auto) { return std::int16_t(i); });
  i_t b([](auto i, auto c) { return std::int16_t(c - 1 - i); });
  z_t r(z_t::storage_type {b, a});
  z_t q(z_t::storage_type {a, b});

  auto stored = [](auto const& p0, auto const& p1)
  {
    using s_t = eve::as_wide_as_t<frozen, std::remove_cvref_t<decltype(p0)>>;
    return s_t(typename s_t::storage_type {p0, p1});
  };

  auto idx  = eve::wide<std::int16_t, eve::width_v<z_t>>([](auto i, auto c) { return c - 1 - i; });
  auto mask = eve::is_even(a);

  TTS_EQUAL(eve::slide_left(r, eve::index<1>),
            stored(eve::slide_left(b, eve::index<1>), eve::slide_left(a, eve::index<1>)));
  TTS_EQUAL(eve::slide_right(r, eve::index<1>),
            stored(eve::slide_right(b, eve::index<1>), eve::slide_right(a, eve::index<1>)));
  TTS_EQUAL(eve::slide_right(q, r, eve::index<1>),
            stored(eve::slide_right(a, b, eve::index<1>), eve::slide_right(b, a, eve::index<1>)));
  TTS_EQUAL(eve::rotate(r, eve::index<1>),
            stored(eve::rotate(b, eve::index<1>), eve::rotate(a, eve::index<1>)));
  TTS_EQUAL(eve::broadcast(r, eve::index<0>),
            stored(eve::broadcast(b, eve::index<0>), eve::broadcast(a, eve::index<0>)));
  TTS_EQUAL(eve::broadcast(r, eve::index<0>, eve::lanes<4>),
            stored(eve::broadcast(b, eve::index<0>, eve::lanes<4>),
                   eve::broadcast(a, eve::index<0>, eve::lanes<4>)));
  TTS_EQUAL(eve::reverse(r), stored(eve::reverse(b), eve::reverse(a)));
  TTS_EQUAL(eve::swap_adjacent(r), stored(eve::swap_adjacent(b), eve::swap_adjacent(a)));
  TTS_EQUAL(eve::lookup(r, idx), stored(eve::lookup(b, idx), eve::lookup(a, idx)));
  TTS_EQUAL(eve::if_else(mask, r, q), stored(eve::if_else(mask, b, a), eve::if_else(mask, a, b)));

  auto [l, h] = r.slice();
  TTS_EQUAL(l, stored(b.slice(eve::lower_), a.slice(eve::lower_)));
  TTS_EQUAL(h, stored(b.slice(eve::upper_), a.slice(eve::upper_)));
  TTS_EQUAL(eve::combine(l, h), r);

  std::array<std::int16_t, z_t::size()> pa, pb;
  eve::store(a, pa.data());
  eve::store(b, pb.data());
  TTS_EQUAL(z_t(eve::soa_ptr(pb.data(), pa.data())), r);

  auto [chunk, count]     = get<0>(eve::compress(r, mask));
  auto [chunk_b, count_b] = get<0>(eve::compress(b, mask));
  TTS_EQUAL(count, count_b);
  TTS_EQUAL(get<0>(chunk), chunk_b);
};

TTS_CASE("Check that eve::wide has no constructor from values that construct does not accept")
{
  using p_t = eve::wide<kumi::tuple<std::int16_t, float>>;

  i_t          a([](auto i, auto) { return std::int16_t(i); });
  f_t          x([](auto i, auto) { return float(i); });
  std::int16_t n = 1;
  float        f = 1.f;

  TTS_EXPECT_NOT_COMPILES(a, { z_t(a, a); });
  TTS_EXPECT_NOT_COMPILES(n, f, { p_t(n, f, f); });
  TTS_EXPECT_NOT_COMPILES(f, { w_t(f); });
  TTS_EXPECT_NOT_COMPILES(x, { w_t(x); });
};
