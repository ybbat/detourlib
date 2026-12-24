#pragma once

#include <algorithm>
#include <meta>
#include <optional>
#include <ranges>
#include <string_view>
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

consteval auto same_named(info scope, std::string_view name) -> std::vector<info> {
  auto name_check = [name](info member) {
    return is_function(member) && has_identifier(member) && identifier_of(member) == name;
  };
  return members_of(scope, std::meta::access_context::unchecked()) | std::ranges::views::filter(name_check) |
         std::ranges::to<std::vector>();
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

consteval auto target_of(const shape& hook) -> std::optional<info> {
  std::optional<info> found;
  auto fn = std::meta::has_template_arguments(hook.fn) ? template_of(hook.fn) : hook.fn;
  for (auto m : same_named(hook.where, identifier_of(fn))) {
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
