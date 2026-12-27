#include <cstddef>
#include <string>

#include <dl/backend/safetyhook.hpp>
#include <dl/dl.hpp>

namespace bench_dl {

// give the hook a side effect so the optimiser can't just remove it
volatile int sink;

[[gnu::noinline]] size_t target(std::string s) { // NOLINT this is what we're testing
  return s.size();
}

using namespace dl::annotations;

struct hooks : dl::modify<^^bench_dl> {
  [[= before]] static void target(const std::string& s) noexcept { sink = static_cast<int>(s.size() + 1); }
};

bool install() {
  return dl::install<^^hooks, dl::backend::safetyhook>();
}
} // namespace bench_dl
