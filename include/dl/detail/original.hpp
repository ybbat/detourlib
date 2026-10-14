#pragma once

#include <meta>
#include <vector>

#include "dl/detail/kind.hpp"

namespace dl::inline v0::detail {

// original is the target as a callable free function i.e. R (*func)(Args...)
// self as first arg if a member func
template <typename R, typename... Args>
struct original {
  R (*fn)(Args...);
  template <typename... A>
  constexpr auto operator()(A&&... args) const -> R {
    return fn(static_cast<A&&>(args)...);
  }
};

struct original_type : kind<original_type> {
  using kind::kind;
  static constexpr auto expected = "expected a dl::original_fn<...>";
  static consteval auto check(info r) -> bool {
    return std::meta::is_type(r) && std::meta::has_template_arguments(r) && std::meta::template_of(r) == ^^original;
  }
};

consteval auto has_implicit_self(function f) -> bool {
  return std::meta::is_class_member(f) && !std::meta::is_static_member(f) &&
         (std::meta::parameters_of(f).empty() ||
          !std::meta::is_explicit_object_parameter(std::meta::parameters_of(f)[0]));
}

// the type of *this inside f
consteval auto self_type_of(function f) -> info {
  auto self = std::meta::parent_of(f);
  if (std::meta::is_const(f))
    self = std::meta::add_const(self);
  if (std::meta::is_volatile(f))
    self = std::meta::add_volatile(self);
  return std::meta::is_rvalue_reference_qualified(f) ? std::meta::add_rvalue_reference(self)
                                                     : std::meta::add_lvalue_reference(self);
}

// "parse" the target and instantiate ^^original<R, self, Args...>
consteval auto original_for(function f) -> original_type {
  std::vector<info> sig{std::meta::return_type_of(f)};
  if (has_implicit_self(f))
    sig.push_back(self_type_of(f));
  for (auto p : std::meta::parameters_of(f))
    sig.push_back(std::meta::type_of(p));
  return std::meta::substitute(^^original, sig);
}

template <info Target>
struct original_fn_t {
  static_assert(function::test(Target), error_of<function>(Target));
  using type = [:info(original_for(Target)):];
};

} // namespace dl::inline v0::detail
