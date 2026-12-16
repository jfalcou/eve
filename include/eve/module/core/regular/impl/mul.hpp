//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

#include <cfenv>
#include <eve/concept/value.hpp>
#include <eve/module/core/constant/valmax.hpp>
#include <eve/module/core/constant/valmin.hpp>
#include <eve/module/core/constant/zero.hpp>
#include <eve/module/core/constant/one.hpp>
#include <eve/module/core/regular/abs.hpp>
#include <eve/module/core/regular/all.hpp>
#include <eve/module/core/regular/bit_cast.hpp>
#include <eve/module/core/regular/bit_xor.hpp>
#include <eve/module/core/regular/bitofsign.hpp>
#include <eve/module/core/regular/floor.hpp>
#include <eve/module/core/regular/fnma.hpp>
#include <eve/module/core/regular/max.hpp>
#include <eve/module/core/regular/min.hpp>
#include <eve/module/core/regular/saturate.hpp>
#include <eve/module/core/regular/sign.hpp>
#include <eve/module/core/regular/two_prod.hpp>
#include <eve/module/core/regular/is_ltz.hpp>
#include <eve/module/core/regular/is_gtz.hpp>
#include <eve/module/core/regular/prev.hpp>
#include <eve/module/core/regular/next.hpp>
#include <eve/traits/updown.hpp>
#include <eve/traits/as_integer.hpp>
#include <eve/traits/as_wides.hpp>

EVE_NAMESPACE::_
{
  // a*b from products of the lower halves of the lanes: mul_low(x, y) multiplies the lower halves of
  // each lane as unsigned integers, gives all bits of the product and ignores the upper halves.
  // The lower bits of a product don't depend on the signs: signed and unsigned differ by a multiple
  // of 2^bits, which is dropped. Unsigned shifts are more universally supported than signed ones.
  template<integral_scalar_value T, width_type N, typename MulLow>
  constexpr wide<T, N> multiply_ints_as_half_ints(wide<T, N> a, wide<T, N> b, MulLow mul_low) noexcept
  {
    using u_t = as_integer_t<wide<T, N>, unsigned>;
    constexpr int half = sizeof(T) * 4;

    auto const ua    = bit_cast(a, as<u_t>{});
    auto const ub    = bit_cast(b, as<u_t>{});
    u_t const  cross = mul_low(ua >> half, ub) + mul_low(ua, ub >> half);
    return bit_cast(mul_low(ua, ub) + (cross << half), as<wide<T, N>>{});
  }

  template<callable_options O, typename... Ts>
   constexpr auto mul_(EVE_REQUIRES(emulated_), O const& o, Ts... ts) noexcept
    requires (_::fp16_should_apply<common_value_t<Ts...>>)
  {
    if constexpr (O::contains(widen))
    {
      return mul[o.drop(widen)](upgrade(ts)...);
    }
    else if constexpr (sizeof...(Ts) > 2)
    {
      using r_t = common_value_t<Ts...>;
      auto r0 = eve::one(as<r_t>{});
      ((r0 = mul[o](r0, ts)), ...);
      return r0;
    }
    else if constexpr (O::contains(upper) || O::contains(lower))
    {
      return _::map(mul[o], ts...);
    }
    else
    {
      return apply_fp16_as_fp32(mul[o], ts...);
    }
  }

  template<typename T>
  static  auto aux1_mul(const T mini, const T maxi) noexcept
  {
    T z = valmax(as<T>{}) / maxi;
    return (z < mini) ? valmax(as<T>{}) : mini * maxi;
  }

  template<typename T,  typename UT>
  static  auto aux2_mul(const auto sgn, const T mini, const T maxi, const UT amini, const UT amaxi) noexcept
  {
    UT z = valmax(as<T>{}) / amaxi;
    return (z < amini) ? (sgn ? valmin(as<T>{}) : valmax(as<T>{})) : mini * maxi;
  }

  template<callable_options O, typename T, typename U>
   constexpr auto mul_(EVE_REQUIRES(cpu_), O const& opts, T a, U b) noexcept
  {
    if constexpr(O::contains(widen))
    {
      return mul[opts.drop(widen)](upgrade(a), upgrade(b));
    }
    else if constexpr(O::contains(mod))
    {
      using r_t =  eve::common_value_t<T, U>;
      auto x = r_t(a);
      auto y = r_t(b);
      auto p = opts[mod].value(as<r_t>{});
      auto [h, l] = eve::two_prod(x, y);
      auto bb = h/p;
      auto cc = eve::floor(bb);
      auto dd = eve::fnma[pedantic](cc, p, h);
      auto g = dd+l;
      g = eve::add[eve::is_ltz(g)](g, p);
      g = eve::sub[g >= p](g, p);
      return g;
    }
    else if constexpr(floating_value<T> && (O::contains(lower) || O::contains(upper) ))
    {
      if constexpr(O::contains(strict))
      {
        auto r = mul[opts.drop(lower, upper, strict)](a, b);
        if constexpr(O::contains(lower))
          return prev(r);
        else
          return next(r);
      }
      else
      {
        auto [r, e] = eve::two_prod(a, b);
        if constexpr(O::contains(lower))
          return eve::prev[eve::is_ltz(e)](r);
        else
          return eve::next[eve::is_gtz(e)](r);
      }
    }
    else if constexpr (plain_scalar_value<T> && simd_value<U>)
    {
      // some backends are optimized for this specific case, let them have
      // a chance to handle it
      return mul[opts](b, a);
    }
    else if constexpr (simd_value<T> && plain_scalar_value<U>)
    {
      return mul[opts](a, T{b});
    }
    else if (std::is_same_v<T, U>)
    {
      if constexpr (O::contains(saturated) && integral_value<T>)
      {
        if constexpr (signed_integral_value<T>)
        {
          if constexpr(scalar_value<T>)
          {
            if constexpr (sizeof(T) <= 4)
            {
              using upw_t = upgrade_t<T>;
              return static_cast<T>(saturate(static_cast<upw_t>(a) * static_cast<upw_t>(b), as<T>{}));
            }
            else if constexpr (sizeof(T) == 8)
            {
              using un_t = std::make_unsigned_t<T>;

              if ((b == 0) || (a == 0)) return zero(as<T>{});

              T sgn = bit_xor(bitofsign(a), bitofsign(b));

              if ((b == valmin(as<T>{})) || (a == valmin(as<T>{})))
              {
                return sgn ? valmin(as<T>{}) : valmax(as<T>{});
              }

              un_t aa  = eve::abs(a);
              un_t bb  = eve::abs(b);

              if( bb >= aa ) return aux2_mul(sgn, a, b, aa, bb);
              else           return aux2_mul(sgn, b, a, bb, aa);
            }
          }
          else // simd
          {
            using elt_t = element_type_t<T>;
            if constexpr (floating_value<T>)
            {
              return a * b;
            }
            else if constexpr (integral_value<T>)
            {
              if constexpr (sizeof(elt_t) <= 4)
              {
                using supw_t = upgrade_t<elt_t>;
                auto z      = mul(convert(a, as<supw_t>()), convert(b, as<supw_t>()));
                auto s      = saturate(z, as<elt_t>());
                return convert(s, as<elt_t>());
              }
              else
              {
                auto that = map(eve::mul[saturated], a, b);
                return that;
              }
            }
          }
        }
        else // unsigned
        {
          if constexpr (scalar_value<T>)
          {
            if constexpr (sizeof(T) <= 4)
            {
              using upw_t = upgrade_t<T>;
              upw_t res   = upw_t(a) * upw_t(b);
              return (res > valmax(as<T>{})) ? valmax(as<T>{}) : static_cast<T>(res);
            }
            else
            {
              auto aux = [](const T& mini, const T& maxi)
              {
                T z = valmax(as<T>{}) / maxi;
                return (z < mini) ? valmax(as<T>{}) : mini * maxi;
              };

              if( b == 0 || a == 0 ) return zero(as<T>{});
              if( b >= a )           return aux(a, b);
              else                   return aux(b, a);
            }
          }
          else // simd
          {
            using elt_t = element_type_t<T>;
            if constexpr (sizeof(elt_t) <= 4)
            {
              using supw_t = upgrade_t<elt_t>;
              auto z      = mul(convert(a, as<supw_t>()), convert(b, as<supw_t>()));
              auto s      = saturate(z, as<elt_t>());
              return convert(s, as<elt_t>());
            }
            else
            {
              auto that = map(eve::mul[saturated], a, b);
              return that;
            }
          }
        }
      }
      else if constexpr (arithmetic_simd_value<T>)
      {
        // some mul ops cannot be handled by the neon backend
        apply<width_v<T>>([&](auto... I) { (a.set(I, a.get(I) * b.get(I)), ...); });
        return a;
      }
      else
      {
        return common_value_t<T, U>(a * b);
      }
    }
  }

  template<callable_options O, typename... Vs>
   constexpr auto mul_(EVE_REQUIRES(cpu_), O const & o, Vs... rs) noexcept
  requires (sizeof...(Vs) != 0)
  {
    using r_t =  eve::common_value_t<Vs...>;
    if constexpr(O::contains(widen))
      return mul[o.drop(widen)](upgrade(rs)...);
    else if constexpr(sizeof...(Vs) == 1)
      return r_t(rs...);
    else if constexpr(O::contains(kahan))
    {
      // kahan being precursor, but this is S. M. Rump, T. Ogita, and S. Oishi algorithm
      // Accurate floating-point summation part I: Faithful rounding.
      // SIAM Journal on Scientific Computing, 31(1):189-224, 2008.
      auto pair_prod = [](auto pair0, auto xi){
        auto [p, eim1] = pair0;
        auto [p1, ec] = two_prod(p, xi);
        auto e2 = fma[pedantic](eim1, xi, ec);
        return zip(p1, e2);
      };
      eve::zipped<r_t, r_t> p0{eve::one(as<r_t>()),eve::zero(as<r_t>())};
      ((p0 = pair_prod(p0,r_t(rs))),...);
      auto [r, e] = p0;
      return r+e;
    }
    else
    {
      if constexpr(scalar_value<r_t> && (sizeof...(Vs)+1 >= expected_width_v<element_type_t<r_t>>))
      {
        auto head = eve::as_wides(eve::one(eve::as<r_t>()), rs...);
        auto s = eve::mul[o](head);
        return butterfly_reduction(s, eve::mul[o]).get(0);
      }
      else
      {
        auto r0 = eve::one(as<r_t>());
        ((r0 = mul[o](r_t(r0),r_t(rs))),...);
        return r0;
      }
    }
  }
}
