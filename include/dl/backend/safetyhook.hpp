#pragma once

#include <utility>

#include <safetyhook.hpp>

namespace dl::inline v0::backend {

struct safetyhook {
  class handle {
    ::safetyhook::InlineHook inline_hook;

  public:
    explicit handle(::safetyhook::InlineHook h) : inline_hook(std::move(h)) {}
    explicit operator bool() const { return static_cast<bool>(inline_hook); }
    auto trampoline() -> void* { return inline_hook.trampoline().data(); }
    auto enable() -> bool { return inline_hook.enable().has_value(); }
  };

  auto hook(void* target, void* detour) -> handle {
    return handle{::safetyhook::create_inline(target, detour, ::safetyhook::InlineHook::Flags::StartDisabled)};
  }
};

} // namespace dl::inline v0::backend
