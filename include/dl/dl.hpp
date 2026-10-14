#pragma once

#if defined(__cpp_impl_reflection)
#define DL_HAS_REFLECTION
#elif defined(__has_feature)
// workaround(clang-p2996): no __cpp_impl_reflection (P2996), so use __has_feature(reflection)
// remove when: no reported issue, check again on updates or when reflection upstreamed
#if __has_feature(reflection)
#define DL_HAS_REFLECTION
#endif
#endif

#ifndef DL_HAS_REFLECTION
#error "C++26 reflection required: GCC 16 with -freflection, or clang-p2996 with -freflection-latest"
#else

#include <algorithm>
#include <meta>
#include <optional>
#include <vector>

#include "dl/detail/compat.hpp"
#include "dl/detail/types.hpp"

namespace dl::inline v0 {

namespace detail {
  // the class or namespace a hook struct modifies
  // h's modify<...> base
  consteval auto modify_base_of(hook_struct h) -> modify_base {
    auto bases = bases_of(h, std::meta::access_context::unchecked());
    // hook_struct neccessarily has a modify base so don't need to handle not found case
    return *std::ranges::find_if(bases, &modify_base::test);
  }

  consteval auto scope_of(hook_struct h) -> scope_ {
    return extract<info>(template_arguments_of(type_of(modify_base_of(h)))[0]);
  }

  // find hook structs in namespace recursively
  consteval auto hook_structs_of(namespace_ ns) -> std::vector<hook_struct> {
    std::vector<hook_struct> out;
    for (auto m : members_of(ns, std::meta::access_context::unchecked())) {
      // note: namespace aliases are skipped by design
      if (auto inner = namespace_::try_from(m))
        for (auto h : hook_structs_of(*inner))
          out.push_back(h);
      else if (auto h = hook_struct::try_from(m))
        out.push_back(*h);
    }
    return out;
  }

  // the hooks declared directly in a hook struct
  consteval auto hooks_of(hook_struct h) -> std::vector<hook> {
    std::vector<hook> out;
    for (auto m : members_of(h, std::meta::access_context::unchecked()))
      if (auto f = hook::try_from(m))
        out.push_back(*f);
    return out;
  }

  // information about a hook from its declaration
  struct shape {
    annotations::when when;
    hook fn;
    std::optional<parameter> self = {};
    std::optional<parameter> result = {};
    std::optional<parameter> original = {};
    std::vector<parameter> args = {};
  };

  consteval auto shape_of(hook h) -> shape {
    shape s{extract<annotations::when>(annotations_of_with_type(h, ^^annotations::when)[0]), h};
    for (auto p : parameters_of(h)) {
      // this
      if (is_explicit_object_parameter(p))
        s.self.emplace(p);
      // [[=result]]
      else if (!annotations_of_with_type(p, ^^annotations::result_t).empty())
        s.result.emplace(p);
      // original_fn<...>
      else if (original_type::test(type_of(p)))
        s.original.emplace(p);
      else
        s.args.push_back(p);
    }
    return s;
  }

} // namespace detail

} // namespace dl::inline v0

#endif // DL_HAS_REFLECTION
