#include <cstddef>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "snitch.hpp"

#include <dl/dl.hpp>

#include "dummy_backend.hpp"

namespace thunk {
using namespace dl::annotations;

// build a record of what ran in what order
std::string log;

// types to let us see when moves/copies happen
struct value {
  int v = 0;
  explicit value(int i) : v(i) {}
  value(const value&) = default;
  value(value&& o) noexcept : v(std::exchange(o.v, 0)) {}
};

struct move_only {
  int v = 0;
  explicit move_only(int i) : v(i) {}
  move_only(const move_only&) = delete;
  move_only(move_only&&) = default;
};

namespace target {
  struct widget {
    int total = 0;
    int add(int a) {
      log += "add ";
      return total += a;
    }
    int doubled(int a) {
      log += "doubled ";
      return a * 2;
    }
    void clear() {
      log += "clear ";
      total = 0;
    }
    int layered(int a) {
      log += "layered ";
      return a * 3;
    }
  };
  int no_args() {
    log += "no_args ";
    return 3;
  }
  int by_value_before(value v) { // NOLINT(performance-unnecessary-value-param)
    return v.v;
  }
  int by_value_after(value v) { // NOLINT(performance-unnecessary-value-param)
    return v.v + 1;
  }
  int take(move_only m) {
    return m.v;
  }
  int risky(int a) {
    log += "risky ";
    return a + 1;
  }
} // namespace target

namespace befores {
  struct widget : dl::modify<^^target::widget> {
    [[= before]] void add(this target::widget& self, int a) { log += std::to_string(self.total + a) + " "; }
  };
  struct fns : dl::modify<^^target> {
    [[= before]] static void no_args() { log += "before "; }
  };
} // namespace befores

TEST_CASE("before runs before the original") {
  dummy_backend b;
  REQUIRE(dl::install<^^befores>(b));

  target::widget w{.total = 1};
  log.clear();
  CHECK(b.detour<int(target::widget&, int)>(0)(w, 2) == 3);
  CHECK(log == "3 add ");

  log.clear();
  CHECK(b.detour<int()>(1)() == 3);
  CHECK(log == "before no_args ");
}

namespace afters {
  struct widget : dl::modify<^^target::widget> {
    [[= after]] void clear(this target::widget& self) { log += std::to_string(self.total) + " "; }
    [[= after]] void add(this target::widget&, int a, [[= result]] int& r) { r += a; }
    [[= after]] int doubled(this target::widget&, int, [[= result]] int r) { return r + 100; }
  };
} // namespace afters

TEST_CASE("after after the original") {
  dummy_backend b;
  REQUIRE(dl::install<^^afters>(b));

  target::widget w{.total = 5};
  log.clear();
  b.detour<void(target::widget&)>(0)(w);
  CHECK(log == "clear 0 ");
  CHECK(b.detour<int(target::widget&, int)>(1)(w, 2) == 4);
  CHECK(b.detour<int(target::widget&, int)>(2)(w, 2) == 104);
}

namespace replaces {
  struct widget : dl::modify<^^target::widget> {
    [[= replace]] int add(this target::widget& self, int a, dl::original_fn<^^target::widget::add> original) {
      return a < 0 ? -1 : original(self, a);
    }
  };
} // namespace replaces

TEST_CASE("replace runs instead of the original, and can call the original") {
  dummy_backend b;
  REQUIRE(dl::install<^^replaces>(b));
  auto add = b.detour<int(target::widget&, int)>(0);

  target::widget w;
  log.clear();
  CHECK(add(w, -1) == -1);
  CHECK(log.empty());
  CHECK(add(w, 2) == 2);
  CHECK(log == "add ");
}

namespace layers {
  struct first : dl::modify<^^target::widget> {
    [[= after]] void layered(this target::widget&, int, [[= result]] int& r) {
      log += "a1(" + std::to_string(r) + ") ";
    }
    [[= before]] void layered(this target::widget&, int) { log += "b1 "; }
  };
  struct second : dl::modify<^^target::widget> {
    [[= replace]] int layered(this target::widget& self, int a, dl::original_fn<^^target::widget::layered> original) {
      log += "r ";
      return original(self, a + 1);
    }
    [[= before]] void layered(this target::widget&, int) { log += "b2 "; }
    [[= after]] void layered(this target::widget&, int, [[= result]] int& r) {
      log += "a2(" + std::to_string(r) + ") ";
      r *= 10;
    }
  };
} // namespace layers

TEST_CASE("layered detours are called in expected order") {
  dummy_backend b;
  REQUIRE(dl::install<^^layers>(b));
  REQUIRE(b.detours.size() == 1);

  target::widget w;
  log.clear();
  CHECK(b.detour<int(target::widget&, int)>(0)(w, 1) == 60);
  CHECK(log == "b1 b2 r layered a2(6) a1(60) ");
}

namespace moves {
  struct fns : dl::modify<^^target> {
    [[= before]] static void by_value_before(value) {}
    [[= after]] static void by_value_after(const value& v) { log += std::to_string(v.v); }
    [[= before]] static void take(const move_only&) {}
    [[= replace]] static int take(move_only m, dl::original_fn<^^target::take> original) {
      return original(std::move(m));
    }
  };
} // namespace moves

TEST_CASE("by-value arguments survive for whoever still needs them") {
  dummy_backend b;
  REQUIRE(dl::install<^^moves>(b));

  CHECK(b.detour<int(value)>(0)(value{1}) == 1);
  log.clear();
  CHECK(b.detour<int(value)>(1)(value{1}) == 2);
  CHECK(log == "1");
  CHECK(b.detour<int(move_only)>(2)(move_only{9}) == 9);
}

namespace throwing {
  struct fns : dl::modify<^^target> {
    [[= before]] static void risky(int /*a*/) { throw std::runtime_error("before"); }
    [[= after]] static int risky(int /*a*/, [[= result]] int /*r*/) { throw std::runtime_error("after"); }
  };
} // namespace throwing

std::vector<std::string> messages;
void log_fn(std::string_view message) {
  messages.emplace_back(message);
}

TEST_CASE("a hook that throws is skipped and logged") {
  dummy_backend b;
  REQUIRE(dl::install<^^throwing>(b, log_fn));
  log.clear();
  messages.clear();

  CHECK(b.detour<int(int)>(0)(2) == 3);
  CHECK(log == "risky ");
  REQUIRE(messages.size() == 2);
  CHECK(messages[0] == "thunk::throwing::fns::risky threw: before");
  CHECK(messages[1] == "thunk::throwing::fns::risky threw: after");
}

namespace uncaught {
  struct fns : dl::modify<^^target> {
    [[= before]] static void risky(int) { throw std::runtime_error("before"); }
  };
} // namespace uncaught

TEST_CASE("verify that the catch_exceptions = false disables the guard") {
  dummy_backend b;
  constexpr dl::options opts{.catch_exceptions = false};
  REQUIRE(dl::install<^^uncaught, opts>(b));
  CHECK_THROWS_AS(b.detour<int(int)>(0)(2), std::runtime_error);
}

} // namespace thunk
