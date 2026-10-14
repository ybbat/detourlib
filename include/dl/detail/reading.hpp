#pragma once

#include <algorithm>
#include <meta>
#include <optional>
#include <vector>

#include "dl/detail/compat.hpp"
#include "dl/detail/kind.hpp"
#include "dl/detail/original.hpp"
#include "dl/hook.hpp"

namespace dl::inline v0::detail {

// modify<...>
struct modify_base : kind<modify_base> {
  using kind::kind;
  static constexpr auto expected = "expected a dl::modify<...> base";
  static consteval auto check(info r) -> bool {
    return std::meta::is_base(r) && std::meta::has_template_arguments(std::meta::type_of(r)) &&
           std::meta::template_of(std::meta::type_of(r)) == ^^modify;
  }
};

// a complete class that derives from a modify<...>
struct hook_struct : kind<hook_struct> {
  using kind::kind;
  static constexpr auto expected = "expected a hook struct (a complete class with a dl::modify<...> base)";
  static consteval auto check(class_ r) -> bool {
    if (!std::meta::is_complete_type(r))
      return false;
    return std::ranges::any_of(std::meta::bases_of(r, std::meta::access_context::unchecked()), &modify_base::test);
  }
};

consteval auto modify_base_of(hook_struct h) -> modify_base {
  auto bases = std::meta::bases_of(h, std::meta::access_context::unchecked());
  // hook_struct neccessarily has a modify base, so don't need to deal with the not found case
  return *std::ranges::find_if(bases, &modify_base::test);
}

consteval auto scope_of(hook_struct h) -> scope {
  return std::meta::extract<info>(std::meta::template_arguments_of(std::meta::type_of(modify_base_of(h)))[0]);
}

// find hook structs in namespace recursively
consteval auto hook_structs_of(namespace_ ns) -> std::vector<hook_struct> {
  std::vector<hook_struct> out;
  for (auto m : std::meta::members_of(ns, std::meta::access_context::unchecked())) {
    // note: namespace aliases are skipped by design
    if (auto inner = namespace_::try_from(m))
      for (auto h : hook_structs_of(*inner))
        out.push_back(h);
    else if (auto h = hook_struct::try_from(m))
      out.push_back(*h);
  }
  return out;
}

// a function with a when annotation
struct hook : kind<hook> {
  using kind::kind;
  static constexpr auto expected = "expected a hook (a function with a single when annotation)";
  static consteval auto check(function r) -> bool {
    return annotations_of_with_type(r, ^^annotations::when).size() == 1;
  }
};

// the hooks declared directly in a hook struct
consteval auto hooks_of(hook_struct h) -> std::vector<hook> {
  std::vector<hook> out;
  for (auto m : std::meta::members_of(h, std::meta::access_context::unchecked()))
    // note: hooks with multiple when annotations are skipped without an error, couldn't think of a clean solution
    if (auto f = hook::try_from(m))
      out.push_back(*f);
  return out;
}

// information about a hook from its declaration
struct shape {
  consteval explicit shape(hook h)
      : when(extract<annotations::when>(annotations_of_with_type(h, ^^annotations::when)[0])), fn(h) {
    for (auto p : std::meta::parameters_of(h)) {
      // this
      if (std::meta::is_explicit_object_parameter(p))
        self.emplace(p);
      // [[=result]]
      else if (!annotations_of_with_type(p, ^^result_tag).empty())
        result.emplace(p);
      // original_fn<...>
      else if (original_type::test(std::meta::type_of(p)))
        original.emplace(p);
      else
        args.push_back(p);
    }
  }

  annotations::when when;
  hook fn;
  std::optional<parameter> self = {};
  std::optional<parameter> result = {};
  std::optional<parameter> original = {};
  std::vector<parameter> args = {};
};

} // namespace dl::inline v0::detail
