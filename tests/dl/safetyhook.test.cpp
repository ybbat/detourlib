#include <string>

#include "snitch.hpp"

#include <dl/backend/safetyhook.hpp>
#include <dl/dl.hpp>

namespace safetyhook_test {

using namespace dl::annotations;

static_assert(dl::hook_backend<dl::backend::safetyhook>); // check concept is satisfied

// build a record of what ran in what order
std::string log;

namespace target {
  struct widget {
    int total = 0;
    [[gnu::noinline]] int add(int a) {
      log += "add ";
      return total += a;
    }
  };
  [[gnu::noinline]] int plus2(int a) {
    log += "plus2 ";
    return a + 2;
  }
} // namespace target

namespace hooks {
  struct widget : dl::modify<^^target::widget> {
    [[= before]] void add(this target::widget& self, int a) {
      log += "before " + std::to_string(self.total) + " + " + std::to_string(a) + " ";
    }
  };
  struct fns : dl::modify<^^target> {
    [[= after]] static int plus2(int /*a*/, [[= result]] int result) {
      log += "after ";
      return result + 1;
    }
  };
} // namespace hooks

namespace other_hooks {
  struct fns : dl::modify<^^target> {
    [[= after]] static int plus2(int /*a*/, [[= result]] int result) {
      log += "afterer ";
      return result + 2;
    }
  };
} // namespace other_hooks

TEST_CASE("safetyook backend hooks successfully") {
  static dl::backend::safetyhook b;
  REQUIRE(dl::install<^^hooks>(b));

  target::widget w{.total = 1};
  log.clear();
  CHECK(w.add(5) == 6);
  CHECK(log == "before 1 + 5 add ");

  log.clear();
  CHECK(target::plus2(5) == 8);
  CHECK(log == "plus2 after ");

  static dl::backend::safetyhook b_other;
  REQUIRE(dl::install<^^other_hooks>(b_other));

  log.clear();
  CHECK(target::plus2(5) == 10);
  CHECK(log == "plus2 after afterer ");
}

} // namespace safetyhook_test
