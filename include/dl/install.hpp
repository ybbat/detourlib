#pragma once

#include <concepts>
#include <cstddef>
#include <meta>

#include "dl/detail/reading.hpp"
#include "dl/detail/resolve.hpp"
#include "dl/detail/thunk.hpp"

namespace dl::inline v0 {

template <typename B>
concept hook_backend = requires(B& b, void* p) {
  { b.hook(p, p) } -> std::same_as<void*>;
  { b.enable() } -> std::same_as<bool>;
};

// TODO: allow install a hook_struct directly? not sure if needed
template <std::meta::info Namespace, hook_backend Backend>
[[nodiscard]] auto install(Backend& b) -> bool {
  static_assert(is_namespace(Namespace), "not a namespace");
  static_assert(!detail::hooks_of_ns(Namespace).empty(), "no hooks found");
  template for (constexpr auto hook : detail::hooks_cached<Namespace>) {
    constexpr auto target = detail::target_cached<hook>;
    static_assert(target.has_value(), "could not find function that fits hook");
    if constexpr (target.has_value()) {
      static_assert(!std::meta::is_virtual(*target) || detail::has_symbol(*target),
                    "virtual target requries symbol annotation");
    }
  }

  static constexpr auto targets = std::define_static_array(detail::targets_in<Namespace>());
  constexpr auto count = targets.size();

  void* volatile addresses[count];
  std::size_t i = 0;
  template for (constexpr auto target : targets) {
    if (detail::thunk<Namespace, target>::next != nullptr)
      return false; // already installed
    void* address = detail::address_of<target>();
    if (address == nullptr)
      return false; // couldn't find target
    addresses[i++] = address;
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
    thunk::next = b.hook(addresses[i++], thunk::detour());
    if (thunk::next == nullptr)
      return false;
  }
  return b.enable();
}

} // namespace dl::inline v0
