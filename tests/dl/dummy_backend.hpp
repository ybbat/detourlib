#pragma once

#include <cstddef>
#include <memory>
#include <vector>

struct dummy_backend {
  struct handle {
    void* trampoline_;
    bool enable_result;
    std::shared_ptr<int> shared;

    explicit operator bool() const { return trampoline_ != nullptr; }
    auto trampoline() -> void* { return trampoline_; }
    auto enable() -> bool { return enable_result; }
  };

  std::vector<void*> targets;
  std::vector<void*> detours;

  bool hook_result = true;
  bool enable_result = true;

  std::shared_ptr<int> shared = std::make_shared<int>(); // lets us count how many hooks are alive

  auto hook(void* target, void* detour) -> handle {
    targets.push_back(target);
    detours.push_back(detour);
    if (!hook_result)
      return {nullptr, enable_result, nullptr};
    return {target, enable_result, shared};
  }

  auto alive() const -> long { return shared.use_count() - 1; }

  template <typename F>
  auto detour(std::size_t i) -> F* {
    return reinterpret_cast<F*>(detours[i]);
  }
};
