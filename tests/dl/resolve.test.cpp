#include <cstring>
#include <string_view>

#include "snitch.hpp"

#include <dl/detail/resolve.hpp>

#include "dl/hook.hpp"

namespace resolve_test {

#ifdef _WIN32
#define TEST_EXPORT __declspec(dllexport)
#else
#define TEST_EXPORT
#endif

extern "C" TEST_EXPORT int exported_func(int a) {
  return a * 2;
}

TEST_CASE("find_exported finds exported functions as expected") {
  CHECK(dl::detail::find_exported(nullptr, "exported_func") == reinterpret_cast<void*>(&exported_func));
  CHECK(dl::detail::find_exported(nullptr, "missing_func") == nullptr);
  CHECK(dl::detail::find_exported("not_loaded.dll", "exported_func") == nullptr);
}

// different mangled names for MSVC vs itanium
#ifdef _MSC_VER
constexpr std::string_view area_symbol = "?area@panel@resolve_test@@UEBAHH@Z";
#else
constexpr std::string_view area_symbol = "_ZNK12resolve_test5panel4areaEi";
#endif

struct panel {
  int scale = 3;
  virtual ~panel() = default;
  [[= dl::symbol{area_symbol}]] TEST_EXPORT virtual int area(int a) const { return a * scale; }
};

TEST_CASE("dl::symbol allows finding address of virtual functions") {
  void* code = dl::detail::address_of<^^panel::area>();
  REQUIRE(code != nullptr);

  // regular &f gives something else
  auto member = &panel::area;
  void* via_member = nullptr;
  std::memcpy(&via_member, &member, sizeof(via_member)); // NOLINT
  REQUIRE(code != via_member);

  panel p;
  CHECK(reinterpret_cast<int (*)(const panel&, int)>(code)(p, 2) == 6);
}

} // namespace resolve_test
