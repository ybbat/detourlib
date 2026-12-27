// baseline; cheapest possible hand written detour

void maythrow(int a);
void report_current_exception_standin() noexcept;

namespace bench_baseline {

[[gnu::noinline]] int target(int a) {
  return (a * 100) - 20;
}

int (*original)(int) = nullptr;

int detour(int a) {
  try {
    maythrow(a);
  } catch (...) {
    report_current_exception_standin();
  }
  return original(a);
}

} // namespace bench_baseline
