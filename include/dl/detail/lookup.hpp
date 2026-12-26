#pragma once

#include <algorithm>
#include <meta>
#include <optional>
#include <ranges>
#include <span>
#include <vector>

#include "dl/detail/original.hpp"
#include "dl/detail/reading.hpp"

namespace dl::inline v0::detail {

using std::meta::info;

consteval auto accepts(info hook_type, info target_type) -> bool {
  if (hook_type == target_type)
    return true;

  // Allow const P& for a by-value P to avoid extra copys
  return is_lvalue_reference_type(hook_type) && remove_reference(hook_type) == add_const(target_type);
}

consteval auto fits(const shape& hook, info target) -> bool {
  if (hook.self.has_value() != has_implicit_self(target))
    return false;
  if (hook.self && is_const(remove_reference(type_of(*hook.self))) != is_const(target))
    return false;

  if (hook.args.size() != parameters_of(target).size())
    return false;

  auto zipped = std::views::zip(hook.args, parameters_of(target));
  return std::ranges::all_of(zipped, [](const auto& tuple) {
    const auto& [hook_param, target_param] = tuple;
    return accepts(type_of(hook_param), type_of(target_param));
  });
}

template <info Scope, info Name>
inline constexpr auto same_named_cached = std::define_static_array(same_named_as<Scope, Name>());

consteval auto target_of(const shape& hook, std::span<const info> candidates) -> std::optional<info> {
  std::optional<info> found;
  for (auto m : candidates) {
    if (!fits(hook, m))
      continue;

    // fail if multiple matches
    if (found)
      return std::nullopt;

    found = m;
  }
  return found;
}

} // namespace dl::inline v0::detail
