#pragma once
#include <meta>
#include <type_traits>

namespace dl::testing {

// whether r is a reflection of the given kind
template <typename Reflection>
consteval auto is(std::meta::info r) -> bool {
  return Reflection::try_from(r).has_value();
}

// whether r converts to Reflection
template <typename Reflection>
consteval auto converts_to(std::meta::info r) -> bool {
  static_cast<void>(Reflection(r));
  return true;
}
template <typename Reflection, std::meta::info R>
concept converts = requires { typename std::bool_constant<converts_to<Reflection>(R)>; };

} // namespace dl::testing
