#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include "snitch.hpp"

#include <dl/dl.hpp>

#include "dummy_backend.hpp"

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

  // alias used to force both these functions to have the same address without relying on compiler doing ICF
  extern "C" int twin_a(int a) {
    return a * 12 + 53;
  }
  extern "C" [[gnu::alias("twin_a")]] int twin_b(int a);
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

namespace install_struct {
  struct widget : dl::modify<^^target::widget> {
    [[= before]] static void make(int /*a*/) {}
  };
  struct shouldntgetinstalled : dl::modify<^^target> {
    [[= before]] static void flush(int /*a*/) {}
  };
} // namespace install_struct

TEST_CASE("install can take a single hook struct") {
  dummy_backend b;

  CHECK(dl::install<^^install_struct::widget>(b));
  REQUIRE(b.targets.size() == 1);
  CHECK(b.targets[0] == reinterpret_cast<void*>(&target::widget::make));
}

namespace pathmatch {
  struct widget {
    [[= before]] void add(this auto& /*self*/, int /*a*/, bool /*b*/) {}
    [[= before]] static void make(int /*a*/) {}
  };
  [[= before]] void flush(int /*a*/) {}
  struct helper {};
} // namespace pathmatch

TEST_CASE("install matches hooks to targets by path") {
  dummy_backend b;

  CHECK(dl::install<^^pathmatch, ^^target>(b));
  CHECK(b.targets.size() == 3);
}

namespace onlystruct {
  struct widget {
    [[= before]] void add(this auto& /*self*/, int /*a*/, bool /*b*/) {}
  };
  struct widget_class {
    [[= before]] void add(this auto& /*self*/, int /*a*/, bool /*b*/) {}
  };
} // namespace onlystruct

TEST_CASE("install matches single struct to target by name") {
  dummy_backend b;

  CHECK(dl::install<^^onlystruct::widget, ^^target>(b));
  CHECK(b.targets.size() == 1);
}

TEST_CASE("install matches single struct to class provided to install") {
  dummy_backend b;

  CHECK(dl::install<^^onlystruct::widget_class, ^^target::widget>(b));
  CHECK(b.targets.size() == 1);
}

namespace overlap {
  struct widget : dl::modify<^^target::widget> {
    [[= before]] void add(this target::widget& /*self*/, int /*a*/, bool /*b*/) {}
    [[= before]] static void make(int /*a*/) {}
  };
  namespace nested {
    struct free_fns : dl::modify<^^target> {
      [[= before]] static void flush(int /*a*/) {}
    };
  } // namespace nested
} // namespace overlap

TEST_CASE("install fails if hook struct already installed") {
  dummy_backend b;

  CHECK(dl::install<^^overlap::widget>(b));
  CHECK(!dl::install<^^overlap>(b));
  CHECK(b.targets.size() == 2); // first install passed and installed 2 hooks, second one fails and installs nothing
}

namespace backend_fail {
  struct free_fns : dl::modify<^^target> {
    [[= before]] static void flush(int /*a*/) {}
  };
} // namespace backend_fail

TEST_CASE("install returns false when backend fails") {
  dummy_backend b;
  b.hook_result = false;

  CHECK(!dl::install<^^backend_fail>(b));
  CHECK(b.targets.size() == 1);
}

namespace twice {
  struct free_fns : dl::modify<^^target> {
    [[= before]] static void flush(int /*a*/) {}
  };
} // namespace twice

TEST_CASE("installing same hooks twice fails") {
  dummy_backend b;

  CHECK(dl::install<^^twice>(b));
  auto size = b.targets.size();
  CHECK(!dl::install<^^twice>(b));
  CHECK(b.targets.size() == size);
}

namespace twins {
  struct twins_hooks : dl::modify<^^target> {
    [[= before]] static void twin_b(int /*a*/) {}
    [[= before]] static void twin_a(int /*a*/) {}
  };
} // namespace twins

TEST_CASE("doesn't attempt to install if multiple targets have same address (ICF case protection)") {
  dummy_backend b;

  CHECK(!dl::install<^^twins>(b));
  CHECK(b.targets.empty());
}

namespace partial {
  struct free_fns : dl::modify<^^target> {
    [[= before]] static void flush(int /*a*/) {}
  };
  struct widget : dl::modify<^^target::widget> {
    [[= before]] static void make(int /*a*/) {}
  };
} // namespace partial

TEST_CASE("failed install removes already created hooks") {
  dummy_backend b;
  b.enable_result = false;
  CHECK(!dl::install<^^partial>(b));
  CHECK(b.targets.size() == 2);
  CHECK(b.alive() == 0);

  b.enable_result = true;
  CHECK(dl::install<^^partial>(b));
  CHECK(b.alive() == 2);
}

namespace logging {
  struct free_fns : dl::modify<^^target> {
    [[= before]] static void flush(int /*a*/) {}
  };
} // namespace logging

std::vector<std::string> messages;
void log_fn(std::string_view message) {
  messages.emplace_back(message);
}

TEST_CASE("install reports failure reason") {
  dummy_backend b;
  b.hook_result = false;
  messages.clear();

  CHECK(!dl::install<^^logging>(b, log_fn));
  REQUIRE(messages.size() == 1);
  CHECK(messages[0] == "backend could not create hook for install::target::flush");
}

} // namespace install
