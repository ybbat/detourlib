#include <dl/backend/safetyhook.hpp>
#include <dl/dl.hpp>

namespace bench_dl {

[[gnu::noinline]] int target(int a) {
  return (a * 100) - 20;
}

using namespace dl::annotations;

struct hooks : dl::modify<^^bench_dl> {
  [[= replace]] static int target(int a, dl::original_fn<^^bench_dl::target> original) noexcept {
    return a < 50 ? 42 : original(a);
  }
};

bool install() {
  return dl::install<^^hooks, dl::backend::safetyhook>();
}
} // namespace bench_dl
