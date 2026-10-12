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
#elif defined(DL_IMPORT_MODULE) && !defined(DL_INCLUDED_FROM_INTERFACE_UNIT)
import dl;
#else

#include "dl/detail/std.hpp"
#include "dl/detail/types.hpp"

namespace dl::inline v0 {

namespace detail {
  using std::meta::info;

  // the class or namespace a hook struct modifies
  // h's modify<...> base
  consteval auto modify_base_of(hook_struct h) -> modify_base {
    for (auto b : bases_of(h, std::meta::access_context::unchecked()))
      if (auto m = modify_base::try_from(b))
        return *m;
    std::unreachable(); // a hook_struct neccessarily has a modify base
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
        out.append_range(hook_structs_of(*inner));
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

} // namespace detail

} // namespace dl::inline v0

#endif // DL_HAS_REFLECTION
