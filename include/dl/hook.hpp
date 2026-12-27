// should be the public facing stuff
#pragma once

#include <cstdint>
#include <meta>
#include <string_view>

#include "dl/detail/original.hpp"

namespace dl::inline v0 {

namespace detail {
  struct result_tag {};
} // namespace detail

struct options {
  bool catch_exceptions = true; // false lets exception reach the caller
};

inline namespace annotations {
  // [[=before]], [[=after]], [[=replace]]
  // designates when the hook runs in relation to the original
  enum class when : std::uint8_t { before, after, replace };
  using enum when;

  // [[=result]]
  // designates which parameter is used for the target's return value
  inline constexpr detail::result_tag result{};
} // namespace annotations

// used as the base of a struct containing hooks, names the class/namespace whose functions the hooks modify
// e.g. `struct blah_hooks : modify<^^blah> {...hooks...};` will let us know to search `blah` for the functions
template <std::meta::info Scope>
struct modify {
  static_assert(std::meta::is_namespace(Scope) || (std::meta::is_type(Scope) && std::meta::is_class_type(Scope) &&
                                                   std::meta::is_complete_type(Scope)),
                "expected a namespace or a complete class type");
};

// to be used as a parameter so hook has access to original function
// e.g. `original_fn<^^blah::func> original`
// will at some point be replaced with `auto original`
// called like `original(args...)` or `original(self, args...)` if a member
template <std::meta::info Target>
using original_fn = detail::original_fn_t<Target>::type;

// [[=dl::symbol{"Blah.dll", "?MangledName"}]]
// used to find target by exported name instead of by address through &target
struct symbol {
  consteval symbol(std::string_view name_) : name(std::define_static_string(name_)) {}
  consteval symbol(std::string_view module_, std::string_view name_)
      : name(std::define_static_string(name_)), module(std::define_static_string(module_)) {}

  const char* name;
  const char* module = nullptr;
};

} // namespace dl::inline v0
