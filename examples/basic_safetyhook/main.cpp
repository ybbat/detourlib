#include <cstdio>

#include <dl/backend/safetyhook.hpp>
#include <dl/dl.hpp>

#include "application.hpp"

using namespace dl::annotations;

struct widget_hooks {
  [[= before]] void add(this auto& self, int a) { std::printf("adding %d to %d\n", a, self.total); }
  [[= after]] void add(this auto&, int, [[= result]] int& total) { total *= 2; }
};

int main() {
  if (!dl::install<^^widget_hooks, ^^app::widget, dl::backend::safetyhook>())
    return 1;

  app::widget w;
  std::printf("%d\n", w.add(5)); // "adding 5 to 0", then 10
}
