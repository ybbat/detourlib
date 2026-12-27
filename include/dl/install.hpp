#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <meta>
#include <optional>
#include <string_view>

#include "dl/detail/log.hpp"
#include "dl/detail/reading.hpp"
#include "dl/detail/resolve.hpp"
#include "dl/detail/thunk.hpp"
#include "dl/hook.hpp"

namespace dl::inline v0 {

namespace detail {
  template <std::meta::info Hook>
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
template <std::meta::info Source, options Opts, hook_backend Backend>
[[nodiscard]] auto install(Backend&& b = Backend{}, log_fn log = nullptr) -> bool {
  static_assert(is_namespace(Source) || detail::has_modify_base(Source) || detail::matches_by_path(Source),
                "not a namespace or a hook struct");
  static_assert(!detail::hooks_cached<Source>.empty(), "no hooks found");

  template for (constexpr auto hook : detail::hooks_cached<Source>) {
    if (detail::installed<hook>) {
      detail::log(log, {detail::name_of<hook>, " is already installed"});
      return false; // hook has already been installed
    }
  }

  template for (constexpr auto hook : detail::hooks_cached<Source>) {
    static_assert(detail::where_cached<Source, hook>.has_value(), "could not find matching hook name");
    constexpr auto target = detail::target_cached<Source, hook>;
    static_assert(!detail::where_cached<Source, hook> || target.has_value(), "could not find function that fits hook");
    if constexpr (target.has_value()) {
      static_assert(!std::meta::is_virtual(*target) || detail::has_symbol(*target),
                    "virtual target requries symbol annotation");
    }
  }

  static constexpr auto targets = std::define_static_array(detail::targets_in<Source>());
  constexpr auto count = targets.size();

  void* volatile addresses[count];
  std::string_view names[count];
  std::size_t i = 0;
  template for (constexpr auto target : targets) {
    void* address = detail::address_of<target>();
    if (address == nullptr) {
      detail::log(log, {detail::target_name<Source, target>, " not found"});
      return false; // couldn't find target
    }
    names[i] = detail::target_name<Source, target>;
    addresses[i++] = address;
  }

  for (i = 0; i < count; i++) {
    for (std::size_t j = i + 1; j < count; j++) {
      if (addresses[i] == addresses[j]) {
        detail::log(log, {names[i], " and ", names[j], " share an address (likely ICF)"});
        return false; // two targets with same address (ICF)
      }
    }
  }

  using handle = decltype(b.hook(nullptr, nullptr));
  std::array<std::optional<handle>, count> handles;

  i = 0;
  template for (constexpr auto target : targets) {
    using thunk = detail::thunk<Source, target, Opts>;
    auto& h = handles[i].emplace(b.hook(addresses[i], thunk::detour()));
    i++;
    if (!h) {
      detail::log(log, {"backend could not create hook for ", detail::target_name<Source, target>});
      return false; // creating hook failed
    }

    thunk::next = h.trampoline();
  }

  detail::log_of<Source> = log;

  i = 0;
  for (auto& h : handles) {
    if (!h || !h->enable()) {
      detail::log(log, {"backend could not create hook for ", names[i]});
      return false; // creating hook failed
    }
    i++;
  }

  [[maybe_unused]] static auto live = std::move(handles); // keep the hooks alive

  template for (constexpr auto hook : detail::hooks_cached<Source>) detail::installed<hook> = true;
  return true;
}

template <std::meta::info Source, hook_backend Backend>
[[nodiscard]] auto install(Backend&& b = Backend{}, log_fn log = nullptr) -> bool {
  return install<Source, options{}>(std::forward<Backend>(b), log);
}

template <std::meta::info Hooks, std::meta::info Scope, options Opts, hook_backend Backend>
[[nodiscard]] auto install(Backend&& b = Backend{}, log_fn log = nullptr) -> bool {
  static_assert(is_namespace(Hooks) ? is_namespace(Scope)
                                    : detail::is_complete_class(Hooks) &&
                                          (std::meta::is_namespace(Scope) || detail::is_complete_class(Scope)),
                "install<^^hooks, ^^scope> takes a namespace of hooks and a namespace, or a struct of hooks and a "
                "namespace/class");
  return install<^^detail::by_path<Hooks, Scope>, Opts>(std::forward<Backend>(b), log);
}

template <std::meta::info Hooks, std::meta::info Scope, hook_backend Backend>
[[nodiscard]] auto install(Backend&& b = Backend{}, log_fn log = nullptr) -> bool {
  return install<Hooks, Scope, options{}>(std::forward<Backend>(b), log);
}

} // namespace dl::inline v0
