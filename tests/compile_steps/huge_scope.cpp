// similar declaration count as <windows.h> (27k)

#include <dl/dl.hpp>

#include "dummy_backend.hpp"

// 10^4 x 3 = 30000 declarations
#define BIG_DECLS(n)                                                                                                   \
  int f##n(int);                                                                                                       \
  struct s##n;                                                                                                         \
  extern int v##n;
#define BIG_10(n)                                                                                                      \
  BIG_DECLS(n##0)                                                                                                      \
  BIG_DECLS(n##1)                                                                                                      \
  BIG_DECLS(n##2)                                                                                                      \
  BIG_DECLS(n##3) BIG_DECLS(n##4) BIG_DECLS(n##5) BIG_DECLS(n##6) BIG_DECLS(n##7) BIG_DECLS(n##8) BIG_DECLS(n##9)
#define BIG_100(n)                                                                                                     \
  BIG_10(n##0)                                                                                                         \
  BIG_10(n##1) BIG_10(n##2) BIG_10(n##3) BIG_10(n##4) BIG_10(n##5) BIG_10(n##6) BIG_10(n##7) BIG_10(n##8) BIG_10(n##9)
#define BIG_1000(n)                                                                                                    \
  BIG_100(n##0)                                                                                                        \
  BIG_100(n##1)                                                                                                        \
  BIG_100(n##2) BIG_100(n##3) BIG_100(n##4) BIG_100(n##5) BIG_100(n##6) BIG_100(n##7) BIG_100(n##8) BIG_100(n##9)
#define BIG_10000                                                                                                      \
  BIG_1000(0)                                                                                                          \
  BIG_1000(1) BIG_1000(2) BIG_1000(3) BIG_1000(4) BIG_1000(5) BIG_1000(6) BIG_1000(7) BIG_1000(8) BIG_1000(9)

namespace big {

BIG_10000

[[gnu::noinline]] int target(int a) {
  return a * 3;
}
} // namespace big

using namespace dl::annotations;

struct big_hooks : dl::modify<^^big> {
  [[= before]] static void target(int /*a*/) {}
};

bool install_big_scope() {
  return dl::install<^^big_hooks, dummy_backend>();
}
