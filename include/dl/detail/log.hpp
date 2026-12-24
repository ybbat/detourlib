#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <meta>
#include <string>
#include <string_view>

namespace dl::inline v0 {
using log_fn = void (*)(std::string_view message);
}

namespace dl::inline v0::detail {

using std::meta::info;

struct message {
  char buf[512]{};
  std::size_t size = 0;

  message(std::initializer_list<std::string_view> parts) noexcept {
    for (auto part : parts) {
      auto n = std::min(part.size(), sizeof(buf) - size);
      std::ranges::copy_n(part.data(), static_cast<std::ptrdiff_t>(n), buf + size);
      size += n;
    }
  }

  operator std::string_view() const noexcept { return {buf, size}; }
};

inline void log(log_fn fn, std::initializer_list<std::string_view> parts) noexcept {
  if (fn == nullptr)
    return;
#if __cpp_exceptions
  try {
    fn(message(parts));
  } catch (...) { // NOLINT(bugprone-empty-catch)
  }
#else
  fn(message(parts));
#endif
}

consteval auto simple_name_of(info r) -> std::string {
  if (std::meta::has_template_arguments(r))
    r = std::meta::template_of(r);
  return std::meta::has_identifier(r) ? std::string(std::meta::identifier_of(r)) : std::string("(no identifier)");
}

// display_string_of doesn't behave the same on every compiler sadly
consteval auto qualified_name_of(info r) -> std::string {
  std::string name = simple_name_of(r);
  for (auto p = std::meta::parent_of(r); p != ^^::; p = std::meta::parent_of(p)) {
    auto prefix = simple_name_of(p);
    prefix += "::";
    name.insert(0, prefix);
  }
  return name;
}

template <info R>
inline constexpr std::string_view name_of = std::define_static_string(qualified_name_of(R));

template <info Source>
inline log_fn log_of = nullptr;

} // namespace dl::inline v0::detail
