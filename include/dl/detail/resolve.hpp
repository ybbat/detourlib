#pragma once

#include <cstring>
#include <meta>
#include <string>
#include <string_view>

#if defined(_WIN32)
// full <windows.h> include would be overkill
struct HINSTANCE__;
extern "C" __declspec(dllimport) HINSTANCE__* __stdcall GetModuleHandleA(const char* module_name);
extern "C"
    __declspec(dllimport) long long(__stdcall* __stdcall GetProcAddress(HINSTANCE__* module, const char* proc_name))();
#else
#include <dlfcn.h>
#endif

#include "dl/detail/compat.hpp"
#include "dl/hook.hpp"

namespace dl::inline v0::detail {

using std::meta::info;

inline auto find_exported(const char* module, const char* name) -> void* {
#if defined(_WIN32)
  HINSTANCE__* handle = GetModuleHandleA(module);
  return handle != nullptr ? reinterpret_cast<void*>(GetProcAddress(handle, name)) : nullptr;
#else
  void* handle = dlopen(module, RTLD_NOW | RTLD_NOLOAD);
  if (handle == nullptr)
    return nullptr;
  void* address = dlsym(handle, name);
  dlclose(handle);
  return address;
#endif
}

consteval auto has_symbol(info target) -> bool {
  return !annotations_of_with_type(target, ^^symbol).empty();
}
consteval auto symbol_of(info target) -> symbol {
  return extract<symbol>(annotations_of_with_type(target, ^^symbol)[0]);
}

consteval auto length_prefixed(std::string_view name) -> std::string {
  std::string digits;
  for (auto n = name.size(); n > 0; n /= 10)
    digits.insert(digits.begin(), static_cast<char>('0' + n % 10));
  return digits + std::string(name);
}

template <info Target>
auto address_of() -> void* {
  if constexpr (has_symbol(Target)) {
    constexpr auto found = symbol_of(Target);
    return find_exported(found.module, found.name);
  } else {
    auto fn = &[:Target:];
    void* code = nullptr;
    std::memcpy(&code, &fn, sizeof(code)); // NOLINT(bugprone-*)
    return code;
  }
}
} // namespace dl::inline v0::detail
