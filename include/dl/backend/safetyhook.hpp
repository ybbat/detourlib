#pragma once

#include <utility>
#include <vector>

#include <safetyhook.hpp>

namespace dl::inline v0::backend {

class safetyhook {
  std::vector<::safetyhook::InlineHook> inline_hooks;

public:
  auto hook(void* target, void* detour) -> void* {
    auto handle = ::safetyhook::create_inline(target, detour, ::safetyhook::InlineHook::Flags::StartDisabled);
    if (!handle)
      return nullptr;
    auto trampoline = handle.trampoline().data(); // need to read before move
    inline_hooks.push_back(std::move(handle));
    return trampoline;
  }

  auto enable() -> bool {
    for (auto& handle : inline_hooks) {
      if (!handle.enable().has_value()) // TODO: disable previously enabled hooks?
        return false;
    }
    return true;
  }
};

} // namespace dl::inline v0::backend
