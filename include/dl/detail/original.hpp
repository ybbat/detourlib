#pragma once

#include <meta>
#include <vector>

namespace dl::inline v0::detail {

using std::meta::info;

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

consteval auto is_original_type(info type) -> bool {
  return std::meta::is_type(type) && std::meta::has_template_arguments(type) &&
         std::meta::template_of(type) == ^^original;
}

consteval auto has_implicit_self(info func) -> bool {
  return std::meta::is_class_member(func) && !std::meta::is_static_member(func) &&
         (std::meta::parameters_of(func).empty() ||
          !std::meta::is_explicit_object_parameter(std::meta::parameters_of(func)[0]));
}

// the type of *this inside f
consteval auto self_type_of(info func) -> info {
  auto self = std::meta::parent_of(func);
  if (std::meta::is_const(func))
    self = std::meta::add_const(self);
  if (std::meta::is_volatile(func))
    self = std::meta::add_volatile(self);
  return std::meta::is_rvalue_reference_qualified(func) ? std::meta::add_rvalue_reference(self)
                                                        : std::meta::add_lvalue_reference(self);
}

// "parse" the target and instantiate ^^original<R, self, Args...>
consteval auto original_for(info func) -> info {
  std::vector<info> sig{std::meta::return_type_of(func)};
  if (has_implicit_self(func))
    sig.push_back(self_type_of(func));
  for (auto p : std::meta::parameters_of(func))
    sig.push_back(std::meta::type_of(p));
  return std::meta::substitute(^^original, sig);
}

template <info TargetFn>
struct original_fn_t {
  static_assert(std::meta::is_function(TargetFn), "expected a dl::original_fn<...>");
  using type = [:info(original_for(TargetFn)):];
};

} // namespace dl::inline v0::detail
