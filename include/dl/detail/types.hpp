// dl's vocabulary (annotations, modify) and type checking for reflections (kinds)
#pragma once

#include <concepts>
#include <cstdint>
#include <meta>
#include <optional>

#include "dl/detail/compat.hpp"

namespace dl::inline v0::detail {
using std::meta::info;

// got frustrated at everything just being an `info` and having to remember what a function takes/returns
// a kind: a test of which reflections it accepts, and what to say when one isn't
template <typename K>
concept kind = requires(std::meta::info r) {
  { K::test(r) } -> std::same_as<bool>;
  { K::expected } -> std::convertible_to<const char*>;
};

template <kind Kind, std::same_as<std::meta::info> = std::meta::info>
struct reflection {
  consteval reflection(std::meta::info candidate) : r(candidate) {
    if (!Kind::test(r))
      throw Kind::expected;
  }

  // i.e. class_kind being a subkind of hook_struct_kind means every hook_struct is a class_
  template <kind Subkind>
    requires std::derived_from<Subkind, Kind>
  consteval reflection(reflection<Subkind> sub) : r(sub) {}

  // ^^ overload
  consteval operator std::meta::info() const { return r; }

  friend consteval auto operator==(reflection, reflection) -> bool = default;

  static consteval auto try_from(std::meta::info r) -> std::optional<reflection> {
    return Kind::test(r) ? std::optional(reflection(r, tested)) : std::nullopt;
  }

private:
  std::meta::info r;

  static constexpr struct tested_t {
  } tested{};

  consteval reflection(std::meta::info candidate, tested_t) : r(candidate) {}
};

struct namespace_kind {
  static constexpr auto expected = "expected a namespace (aliases not allowed)";
  static consteval auto test(std::meta::info r) -> bool { return is_namespace(r) && !is_namespace_alias(r); }
};
using namespace_ = reflection<namespace_kind>;

struct class_kind {
  static constexpr auto expected = "expected a class type (aliases not allowed)";
  static consteval auto test(std::meta::info r) -> bool { return is_type(r) && !is_type_alias(r) && is_class_type(r); }
};
using class_ = reflection<class_kind>;

// where a hook's target is looked up: a namespace, or a complete class
struct scope_kind {
  static constexpr auto expected = "expected a namespace or a complete class type";
  static consteval auto test(std::meta::info r) -> bool {
    return is_namespace(r) || (is_type(r) && is_class_type(r) && is_complete_type(r));
  }
};
using scope_ = reflection<scope_kind>;

} // namespace dl::inline v0::detail

namespace dl::inline v0 {

namespace annotations {
  // [[=before]], [[=after]], [[=replace]]
  // designates when the hook runs in relation to the original
  enum class when : std::uint8_t { before, after, replace };
  using enum when;
} // namespace annotations

// used as the base of a struct containing hooks, names the class/namespace whose functions the hooks modify
// e.g. `struct blah_hooks : modify<^^blah> {...hooks...};` will let us know to search `blah` for the functions
template <std::meta::info Scope>
  requires(detail::scope_kind::test(Scope))
struct modify {};

} // namespace dl::inline v0

namespace dl::inline v0::detail {

// a base specifier naming a dl::modify<...>
struct modify_base_kind {
  static constexpr auto expected = "expected a dl::modify<...> base";
  static consteval auto test(info r) -> bool {
    return is_base(r) && has_template_arguments(type_of(r)) && template_of(type_of(r)) == ^^modify;
  }
};
using modify_base = reflection<modify_base_kind>;

// a complete class that derives from a modify<...>
struct hook_struct_kind : class_kind {
  static constexpr auto expected = "expected a hook struct (a complete class with a dl::modify<...> base)";
  static consteval auto test(info r) -> bool {
    if (!class_kind::test(r) || !is_complete_type(r))
      return false;
    for (auto b : bases_of(r, std::meta::access_context::unchecked()))
      if (modify_base_kind::test(b))
        return true;
    return false;
  }
};
using hook_struct = reflection<hook_struct_kind>;

// a function with a when annotation
struct hook_kind {
  static constexpr auto expected = "expected a hook (a function with a when annotation)";
  static consteval auto test(info r) -> bool {
    return is_function(r) && !annotations_of_with_type(r, ^^annotations::when).empty();
  }
};
using hook = reflection<hook_kind>;

} // namespace dl::inline v0::detail
