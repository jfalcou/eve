//======================================================================================================================
/*
  RABERU - Fancy Parameters Library
  Copyright : RABERU Project Contributors
  SPDX-License-Identifier: BSL-1.0
*/
//======================================================================================================================
#ifndef RABERU_HPP_INCLUDED
#define RABERU_HPP_INCLUDED
#include <cstddef>
#include <type_traits>
#define RBR_FWD(...) static_cast<decltype(__VA_ARGS__)&&>(__VA_ARGS__)
#if defined(_MSC_VER)
#define RBR_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
#else
#define RBR_NO_UNIQUE_ADDRESS [[no_unique_address]]
#endif
namespace rbr
{
  template<typename... Ts> struct types
  {
  };
  struct unknown_key
  {
    using rbr_unknown = void;
  };
}
namespace rbr::_
{
  template<typename T> using declfn_t = auto (*)() noexcept -> T;
  template<typename T, typename...> extern declfn_t<T&&> declval;
  template<typename... Ts> extern declfn_t<void> declval<void, Ts...>;
  template<typename... Ts> struct list
  {
  };
  template<typename... As, typename... Bs> constexpr list<As..., Bs...> operator+(list<As...>, list<Bs...>) noexcept
  {
    return {};
  }
  template<typename K> struct key
  {
  };
  template<bool> struct select
  {
    template<typename T, typename F> using type = F;
  };
  template<> struct select<true>
  {
    template<typename T, typename F> using type = T;
  };
  template<bool C, typename T, typename F> using conditional_t = typename select<C>::template type<T, F>;
  template<typename T, typename... Ts> inline constexpr bool one_of = (std::is_same_v<T, Ts> || ...);
  template<typename... Ts> inline constexpr bool all_unique = true;
  template<typename T, typename... Ts>
  inline constexpr bool all_unique<T, Ts...> = !one_of<T, Ts...> && all_unique<Ts...>;
  struct name_t
  {
    char const* data;
    std::size_t size;
  };
  template<typename T> name_t type_name() noexcept
  {
#if defined(_MSC_VER) && !defined(__clang__)
    char const* f = __FUNCSIG__;
    char const* open = "type_name<";
    char const* close = ">(void)";
#else
    char const* f = __PRETTY_FUNCTION__;
    char const* open = "T = ";
    char const* close = "]";
#endif
    auto starts = [](char const* s, char const* p) {
      while (*p)
        if (*s++ != *p++) return false;
      return true;
    };
    char const* b = f;
    while (*b && !starts(b, open)) ++b;
    while (*open++) ++b;
    char const* e = b;
    char const* last = b;
    while (*e)
    {
      if (starts(e, close)) last = e;
      ++e;
    }
    return {b, static_cast<std::size_t>(last - b)};
  }
  template<typename T, typename OS> OS& print_type(OS& os)
  {
    auto n = type_name<T>();
    os.write(n.data, static_cast<std::make_signed_t<std::size_t>>(n.size));
    return os;
  }
}
namespace rbr::concepts
{
  template<typename K>
  concept keyword = requires { typename std::remove_cvref_t<K>::rbr_keyword; } &&
                    !requires { typename std::remove_cvref_t<K>::rbr_settings; };
  template<typename O>
  concept option = requires { typename std::remove_cvref_t<O>::rbr_option; } &&
                   !requires { typename std::remove_cvref_t<O>::rbr_settings; };
  template<typename F>
  concept flag = keyword<F> && std::remove_cvref_t<F>::is_flag;
  template<typename S>
  concept settings = requires { typename std::remove_cvref_t<S>::rbr_settings; };
  template<typename O, auto Keyword>
  concept exactly =
    option<O> && std::is_same_v<typename std::remove_cvref_t<O>::keyword_type, std::remove_cvref_t<decltype(Keyword)>>;
}
namespace rbr
{
  namespace literals
  {
    template<std::size_t N> struct str
    {
      char data_[N + 1] = {};
      constexpr str(char const (&s)[N + 1]) noexcept
      {
        for (std::size_t i = 0; i < N + 1; ++i) data_[i] = s[i];
      }
      static constexpr std::size_t size() noexcept { return N; }
      constexpr char const* data() const noexcept { return data_; }
    };
    template<std::size_t M> str(char const (&)[M]) -> str<M - 1>;
  }
  template<literals::str ID> struct id_
  {
    template<typename OS> friend OS& operator<<(OS& os, id_ const&)
    {
      os << '\'' << ID.data() << '\'';
      return os;
    }
  };
  template<typename T> struct only_t
  {
    template<typename U> static constexpr bool value = std::is_same_v<U, T>;
  };
  template<typename T> inline constexpr only_t<T> only = {};
  template<typename T> struct like_t
  {
    template<typename U> static constexpr bool value = std::is_same_v<std::remove_cvref_t<U>, T>;
  };
  template<typename T> inline constexpr like_t<T> like = {};
  template<template<class> class Trait> struct if_t
  {
    template<typename U> static constexpr bool value = Trait<U>::value;
  };
  template<template<class> class Trait> inline constexpr if_t<Trait> if_ = {};
  namespace _
  {
    template<typename Keyword, typename Default> struct with_default
    {
      using keyword_type = Keyword;
      RBR_NO_UNIQUE_ADDRESS Default value;
    };
    template<typename ID, typename OS> void print_id(OS& os)
    {
      if constexpr (requires { os << ID{}; }) os << ID{};
      else
      {
        os << '[';
        _::print_type<ID>(os);
        os << ']';
      }
    }
    template<typename K, typename T> constexpr bool accept()
    {
      using stored = std::unwrap_ref_decay_t<T>;
      if constexpr (requires { K::template check<stored>(); }) return K::template check<stored>();
      else return true;
    }
    template<typename K> inline constexpr bool custom_assign = true;
    template<typename ID, typename OS, typename V>
    concept displayable = requires(OS& os, V const& v) { ID{}.display(os, v); };
    template<typename K, typename D>
    concept assignable =
      custom_assign<K> && !requires { typename std::unwrap_ref_decay_t<D>::rbr_call; } && requires(D&& d) {
        { K{} = RBR_FWD(d) } -> concepts::option;
      };
    template<typename K, typename D> constexpr bool accept_default()
    {
      using stored = std::unwrap_ref_decay_t<D>;
      if constexpr (requires { typename stored::rbr_call; })
        return _::accept<K, decltype(_::declval<stored const&>().perform())>();
      else return _::accept<K, D>() || std::is_class_v<stored>;
    }
    template<typename K, typename OS, typename V> void show(OS& os, V const& v)
    {
      if constexpr (requires { K{}.display(os, v); }) K{}.display(os, v);
      else
      {
        if constexpr (requires { K::name(os); }) K::name(os);
        else _::print_id<K>(os);
        os << " : " << v << " (";
        _::print_type<V>(os);
        os << ')';
      }
    }
  }
  template<typename Keyword, typename Value> struct option : _::key<Keyword>
  {
    using rbr_option = void;
    using keyword_type = Keyword;
    using value_type = Value;
    constexpr option() = default;
    template<typename U>
    requires(!std::is_same_v<std::remove_cvref_t<U>, option>)
    explicit constexpr option(U&& u) : value(RBR_FWD(u))
    {
    }
    template<typename OS> friend OS& operator<<(OS& os, option const& o)
    {
      _::show<Keyword>(os, o.value);
      return os;
    }
    RBR_NO_UNIQUE_ADDRESS Value value;
  };
  template<typename Func> struct [[deprecated("Use a function taking the settings as default value")]] call
  {
    using rbr_call = void;
    constexpr explicit call(Func f) : callable(f) {}
    constexpr auto perform() const { return callable(); }
    RBR_NO_UNIQUE_ADDRESS Func callable;
  };
  template<typename Keyword> struct as_keyword
  {
    using rbr_keyword = void;
    using keyword_type = Keyword;
    static constexpr bool is_flag = false;
    template<typename Value>
    requires(!concepts::keyword<Value>) && (_::accept<Keyword, Value>())
    constexpr option<Keyword, std::unwrap_ref_decay_t<Value>> operator=(Value&& v) const
    {
      return option<Keyword, std::unwrap_ref_decay_t<Value>>{RBR_FWD(v)};
    }
    template<typename Default>
    requires(!concepts::keyword<Default>) && (_::assignable<Keyword, Default> || _::accept_default<Keyword, Default>())
    constexpr auto operator|(Default&& d) const
    {
      if constexpr (_::assignable<Keyword, Default>)
      {
        using stored = decltype(std::remove_cvref_t<decltype(Keyword{} = RBR_FWD(d))>::value);
        return _::with_default<Keyword, stored>{(Keyword{} = RBR_FWD(d)).value};
      }
      else return _::with_default<Keyword, std::unwrap_ref_decay_t<Default>>{RBR_FWD(d)};
    }
    friend constexpr bool operator==(Keyword const&, Keyword const&) noexcept { return true; }
  };
  template<typename ID, typename Check = void> struct keyword : as_keyword<keyword<ID, Check>>
  {
    using as_keyword<keyword<ID, Check>>::operator=;
    using id_type = ID;
    constexpr keyword() noexcept = default;
    explicit constexpr keyword(ID const&) noexcept {}
    template<typename C>
    requires(std::is_same_v<C, Check>)
    constexpr keyword(ID const&, C const&) noexcept
    {
    }
    template<typename T> static constexpr bool check()
    {
      if constexpr (!std::is_void_v<Check>) return Check::template value<T>;
      else if constexpr (requires { ID::template check<T>(); }) return ID::template check<T>();
      else return true;
    }
    template<typename OS, typename V>
    requires _::displayable<ID, OS, V>
    void display(OS& os, V const& v) const
    {
      ID{}.display(os, v);
    }
    template<typename OS> static void name(OS& os) { _::print_id<ID>(os); }
  };
  namespace _
  {
    template<typename ID, typename Check> inline constexpr bool custom_assign<keyword<ID, Check>> = false;
  }
  template<typename ID> keyword(ID const&) -> keyword<ID>;
  template<typename ID, typename Check> keyword(ID const&, Check const&) -> keyword<ID, Check>;
  template<typename ID> struct flag : _::key<flag<ID>>
  {
    using rbr_keyword = void;
    using rbr_option = void;
    using keyword_type = flag;
    using value_type = bool;
    using id_type = ID;
    static constexpr bool is_flag = true;
    constexpr flag() noexcept = default;
    explicit constexpr flag(ID const&) noexcept {}
    friend constexpr bool operator==(flag, flag) noexcept { return true; }
    template<typename OS> friend OS& operator<<(OS& os, flag const&)
    {
      _::print_id<ID>(os);
      os << " : set";
      return os;
    }
    template<typename Default>
    friend constexpr _::with_default<flag, std::unwrap_ref_decay_t<Default>> operator|(flag const&, Default&& d)
    {
      return {RBR_FWD(d)};
    }
  };
  template<typename ID> flag(ID const&) -> flag<ID>;
  namespace literals
  {
    template<str ID> consteval auto operator""_id() noexcept
    {
      return id_<ID>{};
    }
    template<str ID> consteval auto operator""_kw() noexcept
    {
      return keyword<id_<ID>>{};
    }
    template<str ID> consteval auto operator""_fl() noexcept
    {
      return flag<id_<ID>>{};
    }
  }
}
namespace rbr
{
  namespace _
  {
    template<typename K, typename V> constexpr V const& get(option<K, V> const& o) noexcept
    {
      return o.value;
    }
    template<typename K, typename V> V stored(option<K, V> const&);
    template<typename K, typename S> inline constexpr bool has = std::is_base_of_v<key<K>, S>;
    template<typename D, typename S> extern D default_result;
    template<typename D, typename S>
    requires requires(D const& d, S const& s) { d(s); }
    extern std::remove_cvref_t<decltype(_::declval<D const&>()(_::declval<S const&>()))> default_result<D, S>;
    template<typename D, typename S>
    requires requires(D const& d) {
      typename D::rbr_call;
      d.perform();
    }
    extern decltype(_::declval<D const&>().perform()) default_result<D, S>;
    template<typename D, typename S> using default_result_t = decltype(default_result<D, S>);
  }
  template<typename... Options> struct settings : Options...
  {
    using rbr_settings = void;
    constexpr settings(Options const&... os)
    requires(_::all_unique<typename Options::keyword_type...>)
      : Options(os)...
    {
    }
    static constexpr std::ptrdiff_t size() noexcept { return sizeof...(Options); }
    template<concepts::keyword K> static constexpr bool contains([[maybe_unused]] K const& k) noexcept
    {
      return _::has<typename K::keyword_type, settings>;
    }
    template<concepts::keyword... Ks> static constexpr bool contains_any([[maybe_unused]] Ks const&... ks) noexcept
    {
      return (_::has<typename Ks::keyword_type, settings> || ...);
    }
    template<concepts::keyword... Ks> static constexpr bool contains_none([[maybe_unused]] Ks const&... ks) noexcept
    {
      return !(_::has<typename Ks::keyword_type, settings> || ...);
    }
    template<concepts::keyword... Ks> static constexpr bool contains_only([[maybe_unused]] Ks const&... ks) noexcept
    {
      return (_::one_of<typename Options::keyword_type, typename Ks::keyword_type...> && ...);
    }
    template<concepts::keyword K> constexpr decltype(auto) operator[]([[maybe_unused]] K const& k) const noexcept
    {
      if constexpr (K::is_flag) return _::has<K, settings>;
      else if constexpr (_::has<typename K::keyword_type, settings>) return _::get<typename K::keyword_type>(*this);
      else return unknown_key{};
    }
    template<typename K, typename D> constexpr decltype(auto) operator[](_::with_default<K, D> const& d) const
    {
      if constexpr (_::has<typename K::keyword_type, settings>) return (*this)[K{}];
      else
      {
        using result = _::default_result_t<D, settings>;
        if constexpr (!K::is_flag)
          static_assert(_::accept<K, result>(), "RABERU - The keyword does not accept the default value");
        if constexpr (requires { d.value(*this); }) return result(d.value(*this));
        else if constexpr (requires { typename D::rbr_call; }) return result(d.value.perform());
        else return result(d.value);
      }
    }
    template<typename OS> friend OS& operator<<(OS& os, settings const& s)
    {
      ((os << static_cast<Options const&>(s) << '\n'), ...);
      return os;
    }
  };
  template<concepts::option... Options> settings(Options const&...) -> settings<Options...>;
}
namespace rbr
{
  namespace _
  {
    template<typename K, typename S> extern unknown_key fetch_type;
    template<typename K, typename S>
    requires(K::is_flag)
    extern bool fetch_type<K, S>;
    template<typename K, typename S>
    requires(!K::is_flag && has<typename K::keyword_type, S>)
    extern decltype(_::stored<typename K::keyword_type>(_::declval<S const&>())) fetch_type<K, S>;
    template<typename K, typename D, typename S> extern default_result_t<D, S> fetch_type<with_default<K, D>, S>;
    template<typename K, typename D, typename S>
    requires(has<typename K::keyword_type, S>)
    extern decltype(fetch_type<K, S>) fetch_type<with_default<K, D>, S>;
    template<typename... Ss> extern settings<std::remove_cvref_t<Ss>...> source;
    template<concepts::settings S> extern std::remove_cvref_t<S> source<S>;
    template<typename K, typename... Ss> using fetch_t = decltype(fetch_type<K, decltype(source<Ss...>)>);
    template<typename... As, typename... Bs, typename A, typename B>
    constexpr auto build(list<As...>, list<Bs...>, A const& a, B const& b)
    {
      return settings<As..., Bs...>{static_cast<As const&>(a)..., static_cast<Bs const&>(b)...};
    }
  }
  template<typename K, concepts::option... Os> constexpr auto fetch(K const& k, Os const&... os) -> _::fetch_t<K, Os...>
  {
    return settings(os...)[k];
  }
  template<typename K, typename... Os> constexpr decltype(auto) fetch(K const& k, settings<Os...> const& s)
  {
    return s[k];
  }
  template<typename... O1s, typename... O2s>
  constexpr auto merge(settings<O1s...> const& opts, settings<O2s...> const& defs)
  {
    using src = settings<O1s...>;
    using kept = decltype((_::list<>{} + ... +
                           _::conditional_t<_::has<typename O2s::keyword_type, src>, _::list<>, _::list<O2s>>{}));
    return _::build(_::list<O1s...>{}, kept{}, opts, defs);
  }
  template<concepts::keyword K, typename... Os>
  constexpr auto drop([[maybe_unused]] K const& k, settings<Os...> const& s)
  {
    using kept = decltype((
      _::list<>{} + ... +
      _::conditional_t<std::is_same_v<typename Os::keyword_type, typename K::keyword_type>, _::list<>, _::list<Os>>{}));
    return _::build(_::list<>{}, kept{}, s, s);
  }
  template<template<class...> class List = types, typename... Os>
  constexpr auto keywords([[maybe_unused]] settings<Os...> const& s)
  {
    return List<typename Os::keyword_type...>{};
  }
  template<template<class...> class List, typename... Os> constexpr auto values(settings<Os...> const& s)
  {
    return List<typename Os::value_type...>{s[typename Os::keyword_type{}]...};
  }
  template<typename F, typename... Os> constexpr decltype(auto) apply(F&& f, settings<Os...> const& s)
  {
    return RBR_FWD(f)(static_cast<Os const&>(s)...);
  }
  template<typename S1, typename S2> struct is_equivalent;
  template<typename... O1s, typename... O2s>
  struct is_equivalent<settings<O1s...>, settings<O2s...>>
    : std::bool_constant<sizeof...(O1s) == sizeof...(O2s) &&
                         (std::is_base_of_v<_::key<typename O1s::keyword_type>, settings<O2s...>> && ...)>
  {
  };
  template<typename S1, typename S2>
  inline constexpr bool is_equivalent_v = is_equivalent<std::remove_cvref_t<S1>, std::remove_cvref_t<S2>>::value;
  namespace result
  {
    template<auto Keyword, typename... Sources> struct fetch
    {
      using type = _::fetch_t<std::remove_cvref_t<decltype(Keyword)>, Sources...>;
    };
    template<auto Keyword, typename... Sources>
    using fetch_t = _::fetch_t<std::remove_cvref_t<decltype(Keyword)>, Sources...>;
    template<typename S1, typename S2> struct merge
    {
      using type = decltype(rbr::merge(_::declval<S1 const&>(), _::declval<S2 const&>()));
    };
    template<typename S1, typename S2>
    using merge_t = decltype(rbr::merge(_::declval<S1 const&>(), _::declval<S2 const&>()));
    template<typename K, typename S> struct drop
    {
      using type = decltype(rbr::drop(_::declval<K const&>(), _::declval<S const&>()));
    };
    template<typename K, typename S> using drop_t = decltype(rbr::drop(_::declval<K const&>(), _::declval<S const&>()));
    template<typename S, template<class...> class List = types> struct keywords;
    template<typename... Os, template<class...> class List> struct keywords<settings<Os...>, List>
    {
      using type = List<typename Os::keyword_type...>;
    };
    template<typename S, template<class...> class List = types>
    using keywords_t = typename keywords<std::remove_cvref_t<S>, List>::type;
    template<typename S, template<class...> class List = types> struct values;
    template<typename... Os, template<class...> class List> struct values<settings<Os...>, List>
    {
      using type = List<typename Os::value_type...>;
    };
    template<typename S, template<class...> class List = types>
    using values_t = typename values<std::remove_cvref_t<S>, List>::type;
  }
}
#undef RBR_FWD
#undef RBR_NO_UNIQUE_ADDRESS
#endif
