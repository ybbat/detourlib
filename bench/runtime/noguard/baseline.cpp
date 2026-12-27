// baseline; cheapest possible hand written detour

void maythrow(int a);

namespace bench_baseline {

[[gnu::noinline]] int target(int a) {
  return (a * 100) - 20;
}

int (*original)(int) = nullptr;

int detour(int a) {
  maythrow(a);
  return original(a);
}

} // namespace bench_baseline
