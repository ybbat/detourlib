// baseline; cheapest possible hand written detour
#include <cstddef>
#include <string>
#include <utility>

namespace bench_baseline {

// give the hook a side effect so the optimiser can't just remove it
volatile int sink;

[[gnu::noinline]] size_t target(std::string s) { // NOLINT this is what we're testing
  return s.size();
}

size_t (*original)(std::string) = nullptr;

size_t detour(std::string s) {
  sink = static_cast<int>(s.size() + 1);
  return original(std::move(s));
}

} // namespace bench_baseline
