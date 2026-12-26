// For differences between reflection implementations
#pragma once

#if defined(__cpp_impl_reflection)
#define DL_HAS_REFLECTION
#elif defined(__has_feature)
// workaround(clang-p2996): no __cpp_impl_reflection (P2996), so use __has_feature(reflection)
// remove when: no reported issue, check again on updates or when reflection upstreamed
#if __has_feature(reflection)
#define DL_HAS_REFLECTION
#define DL_CLANG_FORK
#endif
#endif

#ifndef DL_HAS_REFLECTION
#error "C++26 reflection required: GCC 16 with -freflection, or clang-p2996 with -freflection-latest"
#endif

#include <cstddef>
#include <meta>
#include <span>
#include <string_view>
#include <vector>

namespace dl::inline v0::detail {

#ifdef DL_CLANG_FORK
// workaround(clang-p2996): no annotations_of_with_type, has annotations_of(r, type) instead
// remove when: clang-p2996 or upstream has annotations_of_with_type (P3394R4)
consteval auto annotations_of_with_type(std::meta::info item, std::meta::info type) -> std::vector<std::meta::info> {
  return annotations_of(item, type);
}
#endif

consteval auto same_named(std::meta::info scope, std::string_view name) -> std::vector<std::meta::info> {
  std::vector<std::meta::info> out;
  for (auto m : members_of(scope, std::meta::access_context::unchecked()))
    if (is_function(m) && has_identifier(m) && identifier_of(m) == name)
      out.push_back(m);
  return out;
}

#ifdef DL_CLANG_FORK

// workaround(clang-p2996): members_of spends constexpr steps on each member so a large scope exceeds the step limit
// meaning hooking things like <windows.h> is impossible on clang without raising step limit
// solution for now is to walk chunks of the scope using fork specific internals
// remove when: members_of no longer spends steps per member, or lookup by name is possible
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wlanguage-extension-token" // allows use of metafunction
namespace chunked {
  using std::meta::info;
  inline constexpr info end = ^^std::meta::__range_of_infos::sentinel;
  inline constexpr std::size_t chunk_size = 1000;

  struct chunk {
    info next;
    std::span<const info> matches;
  };

  template <info Cursor, info Name>
  inline constexpr chunk chunk_at = [] {
    std::vector<info> matches;
    auto name = identifier_of(Name);
    info cursor = Cursor;
    for (std::size_t i = 0; i < chunk_size && cursor != end; i++) {
      auto member = __metafunction(std::meta::detail::__metafn_map_decl_to_entity, cursor);
      if (is_function(member) && has_identifier(member) && identifier_of(member) == name)
        matches.push_back(member);
      cursor = __metafunction(std::meta::detail::__metafn_get_next_member_decl_of, cursor, end);
    }
    return chunk{cursor, std::define_static_array(matches)};
  }();

  template <info Cursor, info Name>
  consteval auto collect(std::vector<info>& out) {
    constexpr chunk c = chunk_at<Cursor, Name>;
    out.append_range(c.matches);
    if constexpr (c.next != end)
      collect<c.next, Name>(out);
  }

  // what we actually use. get all functions with Name inside Scope
  template <info Scope, info Name>
  consteval auto same_named_as() -> std::vector<info> {
    std::vector<info> out;
    if constexpr (constexpr info first =
                      __metafunction(std::meta::detail::__metafn_get_begin_member_decl_of, Scope, end);
                  first != end)
      collect<first, Name>(out);
    return out;
  }

  // tiny little smoke test so we can fallback to members_of if internals not available
  namespace tinytest {
    void f(int);
    void f(double);
    struct g {};
  } // namespace tinytest

  inline constexpr bool tinytest_passed = same_named_as<^^tinytest, ^^tinytest::f>() == same_named(^^tinytest, "f") &&
                                          same_named_as<^^tinytest, ^^tinytest::g>().empty();
} // namespace chunked
#pragma clang diagnostic pop
#else
namespace chunked {
  inline constexpr bool tinytest_passed = false;
} // namespace chunked
#endif

template <std::meta::info Scope, std::meta::info Name>
consteval auto same_named_as() -> std::vector<std::meta::info> {
#ifdef DL_CLANG_FORK
  if constexpr (chunked::tinytest_passed)
    return chunked::same_named_as<Scope, Name>();
#endif
  return same_named(Scope, std::meta::identifier_of(Name));
}

#ifdef _MSC_VER
inline constexpr bool msvc_abi = true;
#else
inline constexpr bool msvc_abi = false;
#endif

} // namespace dl::inline v0::detail
