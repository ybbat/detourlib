// baseline; cheapest possible hand written detour
namespace bench_baseline {

// give the hook a side effect so the optimiser can't just remove it
volatile int sink;

[[gnu::noinline]] int target(int a) {
  return (a * 100) - 20;
}

int (*original)(int) = nullptr;

int detour(int a) {
  sink = a;
  return original(a) + sink;
}

} // namespace bench_baseline
