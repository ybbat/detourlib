#pragma once

#include <concepts>
#include <cstring>
#include <meta>

#include "dl/detail/lookup.hpp"
#include "dl/detail/original.hpp"
#include "dl/detail/reading.hpp"
#include "dl/detail/thunk.hpp"

namespace dl::inline v0 {

template <typename B>
concept hook_backend = requires(B& b, void* p) {
  { b.hook(p, p) } -> std::same_as<void*>;
  { b.enable() } -> std::same_as<bool>;
};

namespace detail {
  using std::meta::info;

  template <info Target>
  auto address_of() -> void* {
    auto fn = &[:Target:];
    void* code = nullptr;
    std::memcpy(&code, &fn, sizeof(code)); // NOLINT(bugprone-*)
    return code;
  }
} // namespace detail

// TODO: allow install a hook_struct directly? not sure if needed
template <std::meta::info Namespace, hook_backend Backend>
[[nodiscard]] auto install(Backend& b) -> bool {
  static_assert(is_namespace(Namespace), "not a namespace");
  static_assert(!detail::hooks_of_ns(Namespace).empty(), "no hooks found");
  template for (constexpr auto hook : detail::hooks_cached<Namespace>) {
    static_assert(detail::target_cached<hook>.has_value(), "could not find function that fits hook");
  }

  static constexpr auto targets = std::define_static_array(detail::targets_in<Namespace>());
  constexpr auto count = targets.size();

  void* volatile addresses[count];
  std::size_t i = 0;
  template for (constexpr auto target : targets) {
    if (detail::thunk<Namespace, target>::next != nullptr)
      return false; // already installed
    addresses[i++] = detail::address_of<target>();
  }

  for (i = 0; i < count; i++) {
    for (std::size_t j = i + 1; j < count; j++) {
      if (addresses[i] == addresses[j])
        return false; // two targets with same address (ICF)
    }
  }

  i = 0;
  template for (constexpr auto target : targets) {
    using thunk = detail::thunk<Namespace, target>;
    thunk::next = reinterpret_cast<decltype(thunk::next)>(
        b.hook(addresses[i++], reinterpret_cast<void*>(&thunk::template enter<>)));
    if (thunk::next == nullptr)
      return false;
  }
  return b.enable();
}

} // namespace dl::inline v0
