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
#error "detourlib needs C++26 reflection: GCC 16 with -freflection, or clang-p2996 with -freflection-latest"
#elif defined(DL_IMPORT_MODULE) && !defined(DL_INCLUDED_FROM_INTERFACE_UNIT)
import dl;
#else

namespace dl::inline v0 {} // namespace dl::inline v0

#endif
