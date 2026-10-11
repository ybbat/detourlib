module;
#include <version>
#if !DL_MODULE_IMPORT_STD
// if toolchain doesn't support `import std` then the std headers go inside here
#include "dl/detail/std.hpp"
#elif defined(_LIBCPP_VERSION)
// workaround(clang-p2996): libc++'s std module doesn't export std::meta
// remove when: no reported issue, check again on updates or when reflection upstreamed
#include <meta>
#endif

export module dl;

#if DL_MODULE_IMPORT_STD
import std;
#endif

#define DL_INCLUDED_FROM_INTERFACE_UNIT
export {
#include "dl/dl.hpp"
}
