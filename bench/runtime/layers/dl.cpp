#include <dl/backend/safetyhook.hpp>
#include <dl/dl.hpp>

namespace bench_dl {

// give the hook a side effect so the optimiser can't just remove it
volatile int sink;

[[gnu::noinline]] int target(int a) {
  return (a * 100) - 20;
}

using namespace dl::annotations;

struct hooks : dl::modify<^^bench_dl> {
  [[= before]] static void target(int a) noexcept { bench_dl::sink = a; }
  [[= after]] static void target(int, [[= result]] int& r) noexcept { r += bench_dl::sink; }
};

bool install() {
  return dl::install<^^hooks, dl::backend::safetyhook>();
}
} // namespace bench_dl
