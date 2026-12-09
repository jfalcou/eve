//==================================================================================================
/*
  EVE - Expressive Vector Engine
  Copyright : EVE Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//==================================================================================================
#pragma once

EVE_NAMESPACE
{
template<logical_simd_value Logical>
requires(current_api >= avx512 && !aggregated_abi<Logical>) struct top_bits<Logical>
{
  using logical_type = Logical;
  using scalar_type  = typename as_arithmetic_t<logical_type>::value_type;
  using abi_type     = typename as_arithmetic_t<logical_type>::abi_type;

  static constexpr std::ptrdiff_t static_size   = logical_type::size();
  static constexpr bool           is_aggregated = false;

  static constexpr auto half_size = (static_size/2 > 0) ? static_size/2 : 1;
  using half_logical = logical<wide<scalar_type, half_size>>;

  private:
  static constexpr std::ptrdiff_t min_size = sizeof(scalar_type) == 1 ? 16 : 8;

  using padded_type = std::conditional_t<sizeof(scalar_type) == 1,
                                         eve::logical<eve::wide<std::uint8_t, 16>>,
                                         eve::logical<eve::wide<std::uint16_t, 8>>>;

  public:
  using storage_type = std::conditional_t<(static_size < min_size), padded_type, logical_type>;

  private:
  using raw_storage_type = typename storage_type::storage_type;

  public:
  static constexpr std::ptrdiff_t bits_per_element = 1;
  static constexpr std::ptrdiff_t static_bits_size = static_size * bits_per_element;
  static constexpr bool           is_cheap         = true;

  storage_type storage;

  // constructors ---------------------------------

  EVE_ABI constexpr top_bits() = default;

  EVE_ABI constexpr explicit top_bits(storage_type s) : storage(s) {}

  EVE_ABI constexpr explicit top_bits(logical_type p) requires(
      !std::same_as<storage_type, logical_type>)
      : storage {bit_cast(p, eve::as<storage_type> {})}
  {
    operator&=(top_bits(ignore_none_ {}));
  }

  // -- constructor(ignore)
  template<relative_conditional_expr C> EVE_ABI constexpr explicit top_bits(C c)
  {
    storage = _::cond_to_int<static_size, bits_per_element, raw_storage_type>(drop_never_empty(c));
  }

  // -- constructor: logical + ignore

  EVE_ABI explicit top_bits(logical_type p, relative_conditional_expr auto ignore)
      : top_bits(p)
  {
    operator&=(top_bits(ignore));
  }

  // -- slicing

  EVE_ABI
  kumi::tuple<top_bits<half_logical>, top_bits<half_logical>> slice() const
      requires(Logical::size() > 1)
  {
    auto [l, h] = logical_type{storage.storage()}.slice();
    return {top_bits<half_logical> {l}, top_bits<half_logical> {h}};
  }

  template<std::size_t Slice> EVE_ABI top_bits<half_logical> slice(slice_t<Slice>) const
    requires(Logical::size() > 1)
  {
    auto [l, h] = slice();

    if constexpr( Slice == 0 ) return l;
    else return h;
  }

  // getters/setter ----------------------

  static constexpr std::ptrdiff_t size() { return static_size; }

  EVE_ABI constexpr void set(std::ptrdiff_t i, bool x) { storage.set(i, x); }
  EVE_ABI constexpr bool get(std::ptrdiff_t i) const { return storage.get(i); }

  EVE_ABI constexpr explicit operator bool()
  {
    return storage.storage() != raw_storage_type {0};
  }

  EVE_ABI constexpr auto as_int() const { return storage.storage().value; }

  EVE_ABI constexpr bool operator==(top_bits const& x) const
  {
    return storage.storage() == x.storage.storage();
  }

  EVE_ABI top_bits& operator&=(top_bits x)
  {
    storage = storage && x.storage;
    return *this;
  }

  EVE_ABI top_bits& operator|=(top_bits x)
  {
    storage = storage || x.storage;
    return *this;
  }

  EVE_ABI top_bits& operator^=(top_bits x)
  {
    storage.storage() ^= x.storage.storage();
    return *this;
  }

  EVE_ABI constexpr top_bits operator~() const
  {
    return top_bits {!storage} & top_bits {ignore_none_ {}};
  }

  // streaming ----------------------------------

  EVE_ABI friend std::ostream&
  operator<<(std::ostream& o,
             top_bits      x) requires(current_api >= avx512 && !aggregated_abi<Logical>)
  {
    return o << x.storage.storage();
  }
};

}
