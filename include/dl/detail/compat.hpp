// For differences between reflection implementations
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
#endif

#include <meta>
#include <vector>

namespace dl::inline v0::detail {

#ifdef _LIBCPP_VERSION
// workaround(clang-p2996): no annotations_of_with_type, has annotations_of(r, type) instead
// remove when: clang-p2996 or upstream has annotations_of_with_type (P3394R4)
consteval auto annotations_of_with_type(std::meta::info item, std::meta::info type) -> std::vector<std::meta::info> {
  return annotations_of(item, type);
}
#endif

#ifdef _MSC_VER
inline constexpr bool msvc_abi = true;
#else
inline constexpr bool msvc_abi = false;
#endif

} // namespace dl::inline v0::detail
