#pragma once

#include <concepts>
#include <cstddef>
#include <meta>
#include <optional>
#include <string>
#include <string_view>

namespace dl::inline v0::detail {

using std::meta::info;

template <typename Derived>
// NOLINTNEXTLINE(bugprone-crtp-constructor-accessibility)
class kind {
public:
  static consteval auto test(info r) -> bool {
    using parent = [:remove_cvref(std::meta::type_of(std::meta::parameters_of(^^Derived::check)[0])):];
    // parent being std::meta::info means no other constraints/checks required
    if constexpr (std::same_as<parent, info>)
      return Derived::check(r);
    else
      return parent::test(r) && Derived::check(parent::unchecked(r));
  }

  static consteval auto try_from(info r) -> std::optional<Derived> {
    return test(r) ? std::optional(unchecked(r)) : std::nullopt;
  }

  // NOLINTNEXTLINE(bugprone-crtp-constructor-accessibility)
  consteval kind(info r) : value(r), owner(owner_of(r)) {
    if (!test(value))
      throw Derived::expected;
  }

  const info value;

  // workaround(gcc): needed for parameters of different functions to not be equal
  const info owner;

  consteval operator info() const { return value; }
  friend consteval auto operator==(kind, kind) -> bool = default;

private:
  // kind<hook_kind> wants to call kind<function_kind>::unchecked
  template <typename>
  friend class kind;

  consteval kind(info r, info p) : value(r), owner(p) {}

  static consteval auto owner_of(info r) -> info {
    return std::meta::is_function_parameter(r) ? std::meta::parent_of(r) : info{};
  }

  static consteval auto unchecked(info r) -> Derived { return Derived(r, owner_of(r)); }
};

struct namespace_ : kind<namespace_> {
  using kind::kind;
  static constexpr auto expected = "expected a namespace (aliases not allowed)";
  static consteval auto check(info r) -> bool {
    return std::meta::is_namespace(r) && !std::meta::is_namespace_alias(r);
  }
};

struct class_ : kind<class_> {
  using kind::kind;
  static constexpr auto expected = "expected a class type (aliases not allowed)";
  static consteval auto check(info r) -> bool {
    return std::meta::is_type(r) && !std::meta::is_type_alias(r) && std::meta::is_class_type(r);
  }
};

struct scope : kind<scope> {
  using kind::kind;
  static constexpr auto expected = "expected a namespace or a complete class type";
  static consteval auto check(info r) -> bool {
    return std::meta::is_namespace(r) ||
           (std::meta::is_type(r) && std::meta::is_class_type(r) && std::meta::is_complete_type(r));
  }
};

struct function : kind<function> {
  using kind::kind;
  static constexpr auto expected = "expected a function";
  static consteval auto check(info r) -> bool { return std::meta::is_function(r); }
};

struct parameter : kind<parameter> {
  using kind::kind;
  static constexpr auto expected = "expected a function parameter";
  static consteval auto check(info r) -> bool { return std::meta::is_function_parameter(r); }
};

// "expected ..., got ..." error message
// workaround(clang-p2996): no exception (P3560), errors are just static_asserts in templates for now
// remove when: clang has P3560 support
template <typename Kind>
consteval auto error_of(info r) -> std::string_view {
  if (Kind::test(r))
    return {};
  std::string what(Kind::expected);
  what += ", got ";
  what += std::meta::display_string_of(r);
  return {std::define_static_string(what), what.size()};
}

} // namespace dl::inline v0::detail
