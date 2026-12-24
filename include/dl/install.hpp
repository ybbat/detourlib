#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <meta>
#include <optional>
#include <vector>

#include "dl/detail/reading.hpp"
#include "dl/detail/resolve.hpp"
#include "dl/detail/thunk.hpp"

namespace dl::inline v0 {

namespace detail {
  template <std::meta::info HookStruct>
  inline bool installed = false;
} // namespace detail

// RAII handle for a hook, letting us use backend specific code while our code owns the hook
template <typename Handle>
concept hook_handle = std::movable<Handle> && requires(Handle& handle) {
  { static_cast<bool>(handle) };                  // false if hook creation failed
  { handle.trampoline() } -> std::same_as<void*>; // address of stub that runs the original target
  { handle.enable() } -> std::same_as<bool>;      // patch the target so calls go to the detour
};

// create a disabled hook, passing ownership to caller as a hook_handle
template <typename Backend>
concept hook_backend = requires(Backend& backend, void* target, void* detour) {
  { backend.hook(target, detour) } -> hook_handle; // prepares the hook and returns ownership of it
};

// note: returning false destroys the RAII handles, so there are no partial installs
template <std::meta::info Source, hook_backend Backend>
[[nodiscard]] auto install(Backend&& b = Backend{}) -> bool {
  static_assert(is_namespace(Source) || detail::is_hook_struct(Source), "not a namespace or a hook struct");
  static_assert(!detail::hooks_in(Source).empty(), "no hooks found");

  static constexpr auto hook_structs =
      std::define_static_array(is_namespace(Source) ? detail::hook_structs_of(Source) : std::vector{Source});
  template for (constexpr auto hook_struct : hook_structs) {
    if (detail::installed<hook_struct>)
      return false; // hook_struct has already been installed
  }

  template for (constexpr auto hook : detail::hooks_cached<Source>) {
    constexpr auto target = detail::target_cached<hook>;
    static_assert(target.has_value(), "could not find function that fits hook");
    if constexpr (target.has_value()) {
      static_assert(!std::meta::is_virtual(*target) || detail::has_symbol(*target),
                    "virtual target requries symbol annotation");
    }
  }

  static constexpr auto targets = std::define_static_array(detail::targets_in<Source>());
  constexpr auto count = targets.size();

  void* volatile addresses[count];
  std::size_t i = 0;
  template for (constexpr auto target : targets) {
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

  using handle = decltype(b.hook(nullptr, nullptr));
  std::array<std::optional<handle>, count> handles;

  i = 0;
  template for (constexpr auto target : targets) {
    using thunk = detail::thunk<Source, target>;
    auto& h = handles[i].emplace(b.hook(addresses[i], thunk::detour()));
    i++;
    if (!h)
      return false; // creating hook failed
    thunk::next = h.trampoline();
  }

  for (auto& h : handles) {
    if (!h || !h->enable())
      return false; // enabling hook failed
  }

  [[maybe_unused]] static auto live = std::move(handles); // keep the hooks alive

  template for (constexpr auto hook_struct : hook_structs) detail::installed<hook_struct> = true;
  return true;
}

} // namespace dl::inline v0
