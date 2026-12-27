#include <dl/backend/safetyhook.hpp>
#include <dl/dl.hpp>

void maythrow(int a);

namespace bench_dl {

[[gnu::noinline]] int target(int a) {
  return (a * 100) - 20;
}

using namespace dl::annotations;

struct hooks : dl::modify<^^bench_dl> {
  [[= before]] static void target(int a) { maythrow(a); }
};

bool install() {
  constexpr dl::options options{.catch_exceptions = false};
  return dl::install<^^hooks, options, dl::backend::safetyhook>();
}
} // namespace bench_dl
