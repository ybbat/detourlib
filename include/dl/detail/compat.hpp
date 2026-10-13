// For differences between reflection implementations
#pragma once

#include <meta>
#include <vector>

namespace dl::inline v0::detail {

// workaround(clang-p2996): no std::meta::annotations_of_with_type, has annotations_of(r, type) instead
// remove when: clang-p2996 or upstream has annotations_of_with_type (P3394R4)
template <typename Info = std::meta::info>
consteval auto annotations_of_with_type(Info item, Info type) -> std::vector<std::meta::info> {
  return annotations_of(item, type);
}

} // namespace dl::inline v0::detail
