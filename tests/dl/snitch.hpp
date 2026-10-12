#pragma once
#include <meta>
#include <string_view>
#include <type_traits>
#include <vector>

#include <snitch/snitch_all.hpp> // IWYU pragma: export

namespace snitch {

// helper functions to let snitch print reflections nicely

consteval auto append(small_string_span ss, std::meta::info r) -> bool {
  return append(ss, std::string_view(std::define_static_string(display_string_of(r))));
}

consteval auto append(small_string_span ss, const std::vector<std::meta::info>& rs) -> bool {
  bool ok = append(ss, "{");
  for (bool first = true; auto r : rs) {
    ok = ok && append(ss, first ? "" : ", ", r);
    first = false;
  }
  return ok && append(ss, "}");
}

template <typename R>
concept typed_reflection = !std::is_same_v<R, std::meta::info> && std::is_convertible_v<R, std::meta::info>;
template <typed_reflection R>
consteval auto append(small_string_span ss, const R& r) -> bool {
  return append(ss, std::meta::info(r));
}

template <typed_reflection R>
consteval auto append(small_string_span ss, const std::vector<R>& rs) -> bool {
  bool ok = append(ss, "{");
  for (bool first = true; const auto& r : rs) {
    ok = ok && append(ss, first ? "" : ", ", std::meta::info(r));
    first = false;
  }
  return ok && append(ss, "}");
}

} // namespace snitch

// Reflection (types.hpp) helper methods (probably doesn't belong here, can move later)

template <typename Reflection>
consteval auto is(std::meta::info r) -> bool {
  return Reflection::try_from(r).has_value();
}

template <typename Reflection>
consteval auto converts_to(std::meta::info r) -> bool {
  static_cast<void>(Reflection(r));
  return true;
}
template <typename Reflection, std::meta::info R>
concept converts = requires { typename std::bool_constant<converts_to<Reflection>(R)>; };
