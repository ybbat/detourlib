#pragma once

#include <algorithm>
#include <meta>
#include <optional>
#include <vector>

#include "dl/detail/compat.hpp"
#include "dl/detail/original.hpp"
#include "dl/hook.hpp"

namespace dl::inline v0::detail {

// modify<...>
consteval auto is_modify_base(info r) -> bool {
  return std::meta::is_base(r) && std::meta::has_template_arguments(std::meta::type_of(r)) &&
         std::meta::template_of(std::meta::type_of(r)) == ^^modify;
}

// a complete class that derives from a modify<...>
consteval auto is_hook_struct(info r) -> bool {
  if (!std::meta::is_type(r) || std::meta::is_type_alias(r) || !std::meta::is_class_type(r) ||
      !std::meta::is_complete_type(r))
    return false;
  return std::ranges::any_of(std::meta::bases_of(r, std::meta::access_context::unchecked()), &is_modify_base);
}

consteval auto modify_base_of(info hook) -> info {
  auto bases = std::meta::bases_of(hook, std::meta::access_context::unchecked());
  // hook_struct neccessarily has a modify base, so don't need to deal with the not found case
  return *std::ranges::find_if(bases, &is_modify_base);
}

consteval auto scope_of(info hook) -> info {
  return std::meta::extract<info>(std::meta::template_arguments_of(std::meta::type_of(modify_base_of(hook)))[0]);
}

// find hook structs in namespace recursively
consteval auto hook_structs_of(info ns) -> std::vector<info> {
  std::vector<info> out;
  for (auto m : std::meta::members_of(ns, std::meta::access_context::unchecked())) {
    // note: namespace aliases are skipped by design
    if (std::meta::is_namespace(m) && !std::meta::is_namespace_alias(m))
      for (auto h : hook_structs_of(m))
        out.push_back(h);
    else if (is_hook_struct(m))
      out.push_back(m);
  }
  return out;
}

// a function with a when annotation
consteval auto is_hook(info r) -> bool {
  return std::meta::is_function(r) && annotations_of_with_type(r, ^^annotations::when).size() == 1;
}

// the hooks declared directly in a hook struct
consteval auto hooks_of_hs(info hook_struct) -> std::vector<info> {
  auto scope = scope_of(hook_struct);
  std::vector<info> out;
  for (auto m : std::meta::members_of(hook_struct, std::meta::access_context::unchecked())) {
    // substitute `this auto& self` with `this containingscope& self`
    if (std::meta::is_function_template(m) && std::meta::is_type(scope) && std::meta::can_substitute(m, {scope}))
      m = std::meta::substitute(m, {scope});
    // note: hooks with multiple when annotations are skipped without an error, couldn't think of a clean solution
    if (is_hook(m))
      out.push_back(m);
  }
  return out;
}

// the hooks declared in a namespace
consteval auto hooks_of_ns(info ns) -> std::vector<info> {
  std::vector<info> hooks;
  for (auto hs : hook_structs_of(ns)) {
    hooks.append_range(hooks_of_hs(hs));
  }
  return hooks;
}

// the hooks declared in a namespace or in a single hook struct
consteval auto hooks_in(info hooks) -> std::vector<info> {
  return std::meta::is_namespace(hooks) ? hooks_of_ns(hooks) : hooks_of_hs(hooks);
}

// information about a hook from its declaration
struct shape {
  consteval explicit shape(info hook)
      : when(extract<annotations::when>(annotations_of_with_type(hook, ^^annotations::when)[0])),
        where(scope_of(std::meta::parent_of(hook))), fn(hook) {
    for (auto p : std::meta::parameters_of(hook)) {
      // this
      if (std::meta::is_explicit_object_parameter(p))
        self.emplace(p);
      // [[=result]]
      else if (!annotations_of_with_type(p, ^^result_tag).empty())
        result.emplace(p);
      // original_fn<...>
      else if (is_original_type(std::meta::type_of(p)))
        original.emplace(p);
      else
        args.push_back(p);
    }
  }

  annotations::when when;
  info where;
  info fn;
  std::optional<info> self = {};
  std::optional<info> result = {};
  std::optional<info> original = {};
  std::vector<info> args = {};
};

} // namespace dl::inline v0::detail
