#include <cstring>
#include <vector>

#include "snitch.hpp"

#include <dl/dl.hpp>

namespace install {
using namespace dl::annotations;

namespace target {
  struct widget {
    int add(int a) { return a + 1; }
    int add(int a, bool b) { return b ? a : a + 2; }
    static int make(int a) { return a + 3; }
  };
  int flush(int a) {
    return a + 4;
  }
} // namespace target

namespace hooks {
  struct widget : dl::modify<^^target::widget> {
    [[= before]] void add(this target::widget& /*self*/, int /*a*/, bool /*b*/) {}
    [[= before]] static void make(int /*a*/) {}
  };
  namespace nested {
    struct free_fns : dl::modify<^^target> {
      [[= before]] static void flush(int /*a*/) {}
    };
  } // namespace nested
} // namespace hooks

struct dummy_backend {
  std::vector<void*> targets;
  void* result = this;
  auto hook(void* target, void* /*detour*/) -> void* {
    targets.push_back(target);
    return result;
  }
  auto enable() -> bool { return true; }
};

TEST_CASE("install hooks each target correctly") {
  dummy_backend b;
  CHECK(dl::install<^^hooks>(b));
  REQUIRE(b.targets.size() == 3);

  auto func_ptr = static_cast<int (target::widget::*)(int, bool)>(&target::widget::add);
  void* add_addr = nullptr;
  std::memcpy(&add_addr, &func_ptr, sizeof(void*)); // NOLINT(bugprone-*)
  CHECK(b.targets[0] == add_addr);

  CHECK(b.targets[1] == reinterpret_cast<void*>(&target::widget::make));
  CHECK(b.targets[2] == reinterpret_cast<void*>(&target::flush));
}

TEST_CASE("install returns false when backend fails") {
  dummy_backend b;
  b.result = nullptr;

  CHECK(!dl::install<^^hooks>(b));
}

} // namespace install
