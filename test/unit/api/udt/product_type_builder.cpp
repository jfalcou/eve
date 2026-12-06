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

#include <algorithm>
#include <array>

struct interval : eve::struct_support<interval, float, float>
{
  interval() = default;
  interval(float a, float b) : struct_support {{std::min(a, b), std::max(a, b)}} {}
};

template<> struct eve::product_type_builder<interval>
{
  template<typename Storage, typename Part>
  static auto make(eve::as<Storage>, Part const& a, Part const& b) noexcept
  { return Storage {eve::min(a, b), eve::max(a, b)}; }
};

using w_t = eve::wide<interval>;
using f_t = eve::wide<float, eve::width_v<w_t>>;

TTS_CASE("Check that only the constructor of eve::wide from parts calls eve::product_type_builder")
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

struct frozen : eve::struct_support<frozen, std::int16_t, std::int16_t>
{};

template<> struct eve::product_type_builder<frozen>
{
  template<typename Storage, typename... Parts>
  static auto make(eve::as<Storage>, Parts const&...) noexcept = delete;
};

using z_t = eve::wide<frozen>;
using i_t = eve::wide<std::int16_t, eve::width_v<z_t>>;

TTS_CASE("Check the operations of eve that store the parts without eve::product_type_builder")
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
