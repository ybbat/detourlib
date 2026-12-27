#pragma once

#include <algorithm>
#include <meta>
#include <optional>
#include <span>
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

consteval auto is_complete_class(info r) -> bool {
  return std::meta::is_type(r) && !std::meta::is_type_alias(r) && std::meta::is_class_type(r) &&
         std::meta::is_complete_type(r);
}

// a complete class that derives from a modify<...>
consteval auto has_modify_base(info r) -> bool {
  if (!is_complete_class(r))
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
    else if (has_modify_base(m))
      out.push_back(m);
  }
  return out;
}

// a function with a when annotation
consteval auto is_hook(info r) -> bool {
  return std::meta::is_function(r) && annotations_of_with_type(r, ^^annotations::when).size() == 1;
}

// the hooks declared directly in a hook struct
consteval auto hooks_of_hs(info hook_struct, info scope) -> std::vector<info> {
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

consteval auto hooks_of_hs(info hook_struct) -> std::vector<info> {
  return hooks_of_hs(hook_struct, scope_of(hook_struct));
}

// the hooks declared in a namespace
consteval auto hooks_of_ns(info ns) -> std::vector<info> {
  std::vector<info> hooks;
  for (auto hs : hook_structs_of(ns)) {
    hooks.append_range(hooks_of_hs(hs));
  }
  return hooks;
}

// allows install<^^hooks, ^^scope> where hooks are matched to scope's contents by path
template <info Hooks, info Scope>
struct by_path {};

// does this source find targets by path?
consteval auto matches_by_path(info source) -> bool {
  return std::meta::is_type(source) && std::meta::has_template_arguments(source) &&
         std::meta::template_of(source) == ^^by_path;
}

// find the entity in scope that has the same path as r
// example: hooks::namespace::class -> scope::namespace::class
consteval auto find_by_path(info r, info hooks, info scope) -> std::optional<info> {
  if (r == hooks)
    return scope;
  if (r == ^^::)
    return std::nullopt;
  auto parent = find_by_path(std::meta::parent_of(r), hooks, scope);
  if (!parent)
    return std::nullopt;
  for (auto m : std::meta::members_of(*parent, std::meta::access_context::unchecked())) {
    if (!std::meta::has_identifier(m) || std::meta::identifier_of(m) != std::meta::identifier_of(r))
      continue;
    if (std::meta::is_namespace(r)
            ? std::meta::is_namespace(m) && !std::meta::is_namespace_alias(m)
            : std::meta::is_type(m) && !std::meta::is_type_alias(m) && std::meta::is_class_type(m))
      return m;
  }
  return std::nullopt;
}

// the hooks declared in a namespace (additional handling for by_path)
consteval auto hooks_of_ns_by_path(info ns, info hooks, info scope) -> std::vector<info> {
  std::vector<info> out;

  for (auto m : std::meta::members_of(ns, std::meta::access_context::unchecked())) {
    if (std::meta::is_namespace(m) && !std::meta::is_namespace_alias(m))
      out.append_range(hooks_of_ns_by_path(m, hooks, scope));
    else if (has_modify_base(m))
      out.append_range(hooks_of_hs(m));
    else if (is_complete_class(m))
      out.append_range(hooks_of_hs(m, find_by_path(m, hooks, scope).value_or(m)));
    else if (is_hook(m))
      out.push_back(m);
  }

  return out;
}

consteval auto path_root(info hooks) -> info {
  return std::meta::is_namespace(hooks) ? hooks : std::meta::parent_of(hooks);
}

consteval auto scope_for(info cls, info hooks, info scope) -> std::optional<info> {
  return std::meta::is_namespace(scope) ? find_by_path(cls, path_root(hooks), scope) : std::optional{scope};
}

// hooks declared in a namespace, a single hook struct, or a by_path namespace
consteval auto hooks_in(info source) -> std::vector<info> {
  if (matches_by_path(source)) {
    auto args = std::meta::template_arguments_of(source);
    auto hooks = std::meta::extract<info>(args[0]);
    auto scope = std::meta::extract<info>(args[1]);
    if (std::meta::is_namespace(hooks))
      return hooks_of_ns_by_path(hooks, hooks, scope);
    return has_modify_base(hooks) ? hooks_of_hs(hooks)
                                  : hooks_of_hs(hooks, scope_for(hooks, hooks, scope).value_or(hooks));
  }
  return std::meta::is_namespace(source) ? hooks_of_ns(source) : hooks_of_hs(source);
}

// where are the hook's targets located?
// uses modify<...> if it has one, otherwise looks for matching path
consteval auto where_of(info source, info hook) -> std::optional<info> {
  auto parent = std::meta::parent_of(hook);
  if (has_modify_base(parent))
    return scope_of(parent);
  auto args = std::meta::template_arguments_of(source);
  auto hooks = std::meta::extract<info>(args[0]);
  auto scope = std::meta::extract<info>(args[1]);
  if (std::meta::is_namespace(parent))
    return find_by_path(parent, hooks, scope);
  return scope_for(parent, hooks, scope);
}

// use when can't use cached shape
consteval auto when_of(info hook) -> annotations::when {
  return extract<annotations::when>(annotations_of_with_type(hook, ^^annotations::when)[0]);
}
// information about a hook from its declaration
struct shape {
  consteval explicit shape(info hook)
      : shape(hook, has_modify_base(std::meta::parent_of(hook)) ? scope_of(std::meta::parent_of(hook)) : info{}) {}

  consteval explicit shape(info hook, info where_)
      : when(extract<annotations::when>(annotations_of_with_type(hook, ^^annotations::when)[0])), where(where_),
        fn(hook) {
    std::vector<info> args_v;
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
        args_v.push_back(p);
    }
    args = std::define_static_array(args_v);
  }

  annotations::when when;
  info where;
  info fn;
  std::optional<info> self = {};
  std::optional<info> result = {};
  std::optional<info> original = {};
  std::span<const info> args = {};
};

template <info Hook>
inline constexpr shape shape_cached{Hook};

template <info Hook, info Where>
inline constexpr shape shape_cached_where{Hook, Where};

} // namespace dl::inline v0::detail
