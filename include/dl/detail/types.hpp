// dl's vocabulary and type checking for reflections (kinds)
#pragma once

#include <algorithm>
#include <concepts>
#include <cstdint>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "dl/detail/compat.hpp"

namespace dl::inline v0::detail {
using namespace std::meta;

template <typename K>
class reflection {
  using parent = [:remove_cvref(type_of(parameters_of(^^K::check)[0])):];

public:
  static constexpr auto expected = K::expected;

  static consteval auto test(info r) -> bool {
    // parent being std::meta::info means no other constraints/checks required
    if constexpr (std::same_as<parent, info>)
      return K::check(r);
    else
      return parent::test(r) && K::check(parent::unchecked(r));
  }

  static consteval auto try_from(info r) -> std::optional<reflection> {
    return test(r) ? std::optional(unchecked(r)) : std::nullopt;
  }

  consteval reflection(info candidate) : value(candidate), owner(owner_of(candidate)) {
    if (!test(value))
      throw K::expected;
  }

  const info value;

  // workaround(gcc): needed for parameters of different functions to not be equal
  const info owner;

  consteval operator info() const { return value; }
  friend consteval auto operator==(reflection, reflection) -> bool = default;

private:
  // all reflection>hook_kind> to call reflection<function_kind>::unchecked
  template <typename>
  friend class reflection;

  consteval reflection(info candidate, info owned_by) : value(candidate), owner(owned_by) {}

  static consteval auto owner_of(info r) -> info { return is_function_parameter(r) ? parent_of(r) : info{}; }
  static consteval auto unchecked(info r) -> reflection { return {r, owner_of(r)}; }
};

struct namespace_kind {
  static constexpr auto expected = "expected a namespace (aliases not allowed)";
  static consteval auto check(std::meta::info r) -> bool { return is_namespace(r) && !is_namespace_alias(r); }
};
using namespace_ = reflection<namespace_kind>;

struct class_kind {
  static constexpr auto expected = "expected a class type (aliases not allowed)";
  static consteval auto check(std::meta::info r) -> bool { return is_type(r) && !is_type_alias(r) && is_class_type(r); }
};
using class_ = reflection<class_kind>;

// where a hook's target is looked up: a namespace, or a complete class
struct scope_kind {
  static constexpr auto expected = "expected a namespace or a complete class type";
  static consteval auto check(std::meta::info r) -> bool {
    return is_namespace(r) || (is_type(r) && is_class_type(r) && is_complete_type(r));
  }
};
using scope_ = reflection<scope_kind>;

struct function_kind {
  static constexpr auto expected = "expected a function";
  static consteval auto check(std::meta::info r) -> bool { return is_function(r); }
};
using function = reflection<function_kind>;

// "expected ..., got ..." error message
// workaround(clang-p2996): no std::meta::exception (P3560), errors are just static_asserts in templates for now
// remove when: clang has P3560 support
template <typename Kind>
consteval auto error_of(std::meta::info r) -> std::string_view {
  if (Kind::test(r))
    return {};
  std::string what(Kind::expected);
  what += ", got ";
  what += display_string_of(r);
  return {std::define_static_string(what), what.size()};
}

} // namespace dl::inline v0::detail

namespace dl::inline v0 {

namespace annotations {
  // [[=before]], [[=after]], [[=replace]]
  // designates when the hook runs in relation to the original
  enum class when : std::uint8_t { before, after, replace };
  using enum when;

  // [[=restult]]
  // designate which parameter is used for the target's return value
  inline constexpr struct result_t {
  } result{};
} // namespace annotations

// used as the base of a struct containing hooks, names the class/namespace whose functions the hooks modify
// e.g. `struct blah_hooks : modify<^^blah> {...hooks...};` will let us know to search `blah` for the functions
template <std::meta::info Scope>
struct modify {
  static_assert(detail::scope_::test(Scope), detail::error_of<detail::scope_>(Scope));
};

namespace detail {
  // temporary: will eventually replace this with `auto original` support

  // original is the target as a callable free function i.e. R (*func)(Args...)
  // with self as first arg if a member func
  template <typename R, typename... Args>
  struct original {
    R (*fn)(Args...);
    constexpr auto operator()(Args... args) const -> R { return fn(static_cast<Args&&>(args)...); }
  };

  // TODO: better structure layout for all these kinds and namespaces being mixed up etc
  struct original_kind {
    static constexpr auto expected = "expected a dl::original_fn<...>";
    static consteval auto check(info r) -> bool {
      return is_type(r) && has_template_arguments(r) && template_of(r) == ^^original;
    }
  };
  using original_type = reflection<original_kind>;

  // a non-static member without an explicit object parameter
  consteval auto has_implicit_self(function f) -> bool {
    return is_class_member(f) && !is_static_member(f) &&
           (parameters_of(f).empty() || !is_explicit_object_parameter(parameters_of(f)[0]));
  }

  // the type of *this inside f
  consteval auto self_type_of(function f) -> info {
    auto self = parent_of(f);
    if (is_const(f))
      self = add_const(self);
    if (is_volatile(f))
      self = add_volatile(self);
    return is_rvalue_reference_qualified(f) ? add_rvalue_reference(self) : add_lvalue_reference(self);
  }

  // "parse" the target and instantiate ^^original<R, self, Args...>
  consteval auto original_for(function f) -> original_type {
    std::vector<info> sig{return_type_of(f)};
    if (has_implicit_self(f))
      sig.push_back(self_type_of(f));
    for (auto p : parameters_of(f))
      sig.push_back(type_of(p));
    return substitute(^^original, sig);
  }

  template <info Target>
  struct original_fn_t {
    static_assert(function::test(Target), error_of<function>(Target));
    using type = [:info(original_for(Target)):];
  };
} // namespace detail

// to be used as a parameter so hook has access to original function
// e.g. `original_fn<^^blah::func> original`
// called like `original(args...)` or `original(self, args...)` if a member
template <std::meta::info Target>
using original_fn = detail::original_fn_t<Target>::type;

} // namespace dl::inline v0

namespace dl::inline v0::detail {

// a base specifier naming a dl::modify<...>
struct modify_base_kind {
  static constexpr auto expected = "expected a dl::modify<...> base";
  static consteval auto check(info r) -> bool {
    return is_base(r) && has_template_arguments(type_of(r)) && template_of(type_of(r)) == ^^modify;
  }
};
using modify_base = reflection<modify_base_kind>;

// a complete class that derives from a modify<...>
struct hook_struct_kind {
  static constexpr auto expected = "expected a hook struct (a complete class with a dl::modify<...> base)";
  static consteval auto check(class_ r) -> bool {
    if (!is_complete_type(r))
      return false;
    return std::ranges::any_of(bases_of(r, std::meta::access_context::unchecked()), &modify_base::test);
  }
};
using hook_struct = reflection<hook_struct_kind>;

// a function with a when annotation
struct hook_kind {
  static constexpr auto expected = "expected a hook (a function with a when annotation)";
  static consteval auto check(function r) -> bool { return !annotations_of_with_type(r, ^^annotations::when).empty(); }
};
using hook = reflection<hook_kind>;

struct parameter_kind {
  static constexpr auto expected = "expected a function parameter";
  static consteval auto check(info r) -> bool { return is_function_parameter(r); }
};
using parameter = reflection<parameter_kind>;

} // namespace dl::inline v0::detail
