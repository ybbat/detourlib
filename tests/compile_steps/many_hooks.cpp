// 100 hooks of every kind; "somewhat" realistic

#include <string>

#include <dl/dl.hpp>

#include "dummy_backend.hpp"

using namespace dl::annotations;

namespace app0 {
struct widget {
  int total = 0;
  [[gnu::noinline]] int m0(int a) { return total += a + 0; }
  [[gnu::noinline]] int m1(int a) { return total += a + 1; }
  [[gnu::noinline]] int m2(int a) { return total += a + 2; }
  [[gnu::noinline]] int m3(int a) { return total += a + 3; }
  [[gnu::noinline]] int m4(int a) { return total += a + 4; }
  [[gnu::noinline]] int m5(int a) { return total += a + 5; }
  [[gnu::noinline]] int m6(int a) { return total += a + 6; }
  [[gnu::noinline]] int m7(int a) { return total += a + 7; }
  [[gnu::noinline]] int m8(int a) { return total += a + 8; }
  [[gnu::noinline]] int m9(int a) { return total += a + 9; }
  [[gnu::noinline]] void set(int a) { total = a + 0; }
  [[gnu::noinline]] void set(const std::string& s) { total = static_cast<int>(s.size()) + 0; }
  [[gnu::noinline]] static int make(int a) { return a * 2; }
};
} // namespace app0

namespace app1 {
struct widget {
  int total = 0;
  [[gnu::noinline]] int m0(int a) { return total += a + 10; }
  [[gnu::noinline]] int m1(int a) { return total += a + 11; }
  [[gnu::noinline]] int m2(int a) { return total += a + 12; }
  [[gnu::noinline]] int m3(int a) { return total += a + 13; }
  [[gnu::noinline]] int m4(int a) { return total += a + 14; }
  [[gnu::noinline]] int m5(int a) { return total += a + 15; }
  [[gnu::noinline]] int m6(int a) { return total += a + 16; }
  [[gnu::noinline]] int m7(int a) { return total += a + 17; }
  [[gnu::noinline]] int m8(int a) { return total += a + 18; }
  [[gnu::noinline]] int m9(int a) { return total += a + 19; }
  [[gnu::noinline]] void set(int a) { total = a + 1; }
  [[gnu::noinline]] void set(const std::string& s) { total = static_cast<int>(s.size()) + 1; }
  [[gnu::noinline]] static int make(int a) { return a * 3; }
};
} // namespace app1

namespace app2 {
struct widget {
  int total = 0;
  [[gnu::noinline]] int m0(int a) { return total += a + 20; }
  [[gnu::noinline]] int m1(int a) { return total += a + 21; }
  [[gnu::noinline]] int m2(int a) { return total += a + 22; }
  [[gnu::noinline]] int m3(int a) { return total += a + 23; }
  [[gnu::noinline]] int m4(int a) { return total += a + 24; }
  [[gnu::noinline]] int m5(int a) { return total += a + 25; }
  [[gnu::noinline]] int m6(int a) { return total += a + 26; }
  [[gnu::noinline]] int m7(int a) { return total += a + 27; }
  [[gnu::noinline]] int m8(int a) { return total += a + 28; }
  [[gnu::noinline]] int m9(int a) { return total += a + 29; }
  [[gnu::noinline]] void set(int a) { total = a + 2; }
  [[gnu::noinline]] void set(const std::string& s) { total = static_cast<int>(s.size()) + 2; }
  [[gnu::noinline]] static int make(int a) { return a * 4; }
};
} // namespace app2

namespace app3 {
struct widget {
  int total = 0;
  [[gnu::noinline]] int m0(int a) { return total += a + 30; }
  [[gnu::noinline]] int m1(int a) { return total += a + 31; }
  [[gnu::noinline]] int m2(int a) { return total += a + 32; }
  [[gnu::noinline]] int m3(int a) { return total += a + 33; }
  [[gnu::noinline]] int m4(int a) { return total += a + 34; }
  [[gnu::noinline]] int m5(int a) { return total += a + 35; }
  [[gnu::noinline]] int m6(int a) { return total += a + 36; }
  [[gnu::noinline]] int m7(int a) { return total += a + 37; }
  [[gnu::noinline]] int m8(int a) { return total += a + 38; }
  [[gnu::noinline]] int m9(int a) { return total += a + 39; }
  [[gnu::noinline]] void set(int a) { total = a + 3; }
  [[gnu::noinline]] void set(const std::string& s) { total = static_cast<int>(s.size()) + 3; }
  [[gnu::noinline]] static int make(int a) { return a * 5; }
};
} // namespace app3

namespace app4 {
struct widget {
  int total = 0;
  [[gnu::noinline]] int m0(int a) { return total += a + 40; }
  [[gnu::noinline]] int m1(int a) { return total += a + 41; }
  [[gnu::noinline]] int m2(int a) { return total += a + 42; }
  [[gnu::noinline]] int m3(int a) { return total += a + 43; }
  [[gnu::noinline]] int m4(int a) { return total += a + 44; }
  [[gnu::noinline]] int m5(int a) { return total += a + 45; }
  [[gnu::noinline]] int m6(int a) { return total += a + 46; }
  [[gnu::noinline]] int m7(int a) { return total += a + 47; }
  [[gnu::noinline]] int m8(int a) { return total += a + 48; }
  [[gnu::noinline]] int m9(int a) { return total += a + 49; }
  [[gnu::noinline]] void set(int a) { total = a + 4; }
  [[gnu::noinline]] void set(const std::string& s) { total = static_cast<int>(s.size()) + 4; }
  [[gnu::noinline]] static int make(int a) { return a * 6; }
};
} // namespace app4

namespace lib {
[[gnu::noinline]] int f0(int a) {
  return a * 3;
}
[[gnu::noinline]] int f1(int a) {
  return a * 4;
}
[[gnu::noinline]] int f2(int a) {
  return a * 5;
}
[[gnu::noinline]] int f3(int a) {
  return a * 6;
}
[[gnu::noinline]] int f4(int a) {
  return a * 7;
}
[[gnu::noinline]] int f5(int a) {
  return a * 8;
}
[[gnu::noinline]] int f6(int a) {
  return a * 9;
}
[[gnu::noinline]] int f7(int a) {
  return a * 10;
}
[[gnu::noinline]] int f8(int a) {
  return a * 11;
}
[[gnu::noinline]] int f9(int a) {
  return a * 12;
}
[[gnu::noinline]] int f10(int a) {
  return a * 13;
}
[[gnu::noinline]] int f11(int a) {
  return a * 14;
}
[[gnu::noinline]] int f12(int a) {
  return a * 15;
}
[[gnu::noinline]] int f13(int a) {
  return a * 16;
}
[[gnu::noinline]] int f14(int a) {
  return a * 17;
}
[[gnu::noinline]] int f15(int a) {
  return a * 18;
}
[[gnu::noinline]] int f16(int a) {
  return a * 19;
}
[[gnu::noinline]] int f17(int a) {
  return a * 20;
}
[[gnu::noinline]] int f18(int a) {
  return a * 21;
}
[[gnu::noinline]] int f19(int a) {
  return a * 22;
}
[[gnu::noinline]] int f20(int a) {
  return a * 23;
}
[[gnu::noinline]] int f21(int a) {
  return a * 24;
}
[[gnu::noinline]] int f22(int a) {
  return a * 25;
}
[[gnu::noinline]] int f23(int a) {
  return a * 26;
}
[[gnu::noinline]] int f24(int a) {
  return a * 27;
}
[[gnu::noinline]] int f25(int a) {
  return a * 28;
}
[[gnu::noinline]] int f26(int a) {
  return a * 29;
}
[[gnu::noinline]] int f27(int a) {
  return a * 30;
}
[[gnu::noinline]] int f28(int a) {
  return a * 31;
}
[[gnu::noinline]] int f29(int a) {
  return a * 32;
}
[[gnu::noinline]] std::string name(int a) {
  return std::to_string(a);
}
} // namespace lib

namespace hooks {
struct widget0 : dl::modify<^^app0::widget> {
  [[= before]] void m0(this auto& self, int a) { self.total += a; }
  [[= after]] void m1(this app0::widget&, int, [[= result]] int& r) { r += 1; }
  [[= before]] void m2(this auto& self, int a) { self.total += a; }
  [[= after]] void m3(this app0::widget&, int, [[= result]] int& r) { r += 1; }
  [[= replace]] int m4(this app0::widget& self, int a, dl::original_fn<^^app0::widget::m4> original) {
    return original(self, a);
  }
  [[= before]] void m5(this auto& self, int a) { self.total += a; }
  [[= after]] void m6(this app0::widget&, int, [[= result]] int& r) { r += 1; }
  [[= before]] void m7(this auto& self, int a) { self.total += a; }
  [[= after]] void m8(this app0::widget&, int, [[= result]] int& r) { r += 1; }
  [[= replace]] int m9(this app0::widget& self, int a, dl::original_fn<^^app0::widget::m9> original) {
    return original(self, a);
  }
  [[= before]] void set(this app0::widget&, int) {}
  [[= before]] void set(this app0::widget&, const std::string&) {}
  [[= after]] static void make(int, [[= result]] int& r) { r += 1; }
};

struct widget1 : dl::modify<^^app1::widget> {
  [[= before]] void m0(this auto& self, int a) { self.total += a; }
  [[= after]] void m1(this app1::widget&, int, [[= result]] int& r) { r += 1; }
  [[= before]] void m2(this auto& self, int a) { self.total += a; }
  [[= after]] void m3(this app1::widget&, int, [[= result]] int& r) { r += 1; }
  [[= replace]] int m4(this app1::widget& self, int a, dl::original_fn<^^app1::widget::m4> original) {
    return original(self, a);
  }
  [[= before]] void m5(this auto& self, int a) { self.total += a; }
  [[= after]] void m6(this app1::widget&, int, [[= result]] int& r) { r += 1; }
  [[= before]] void m7(this auto& self, int a) { self.total += a; }
  [[= after]] void m8(this app1::widget&, int, [[= result]] int& r) { r += 1; }
  [[= replace]] int m9(this app1::widget& self, int a, dl::original_fn<^^app1::widget::m9> original) {
    return original(self, a);
  }
  [[= before]] void set(this app1::widget&, int) {}
  [[= before]] void set(this app1::widget&, const std::string&) {}
  [[= after]] static void make(int, [[= result]] int& r) { r += 1; }
};

struct widget2 : dl::modify<^^app2::widget> {
  [[= before]] void m0(this auto& self, int a) { self.total += a; }
  [[= after]] void m1(this app2::widget&, int, [[= result]] int& r) { r += 1; }
  [[= before]] void m2(this auto& self, int a) { self.total += a; }
  [[= after]] void m3(this app2::widget&, int, [[= result]] int& r) { r += 1; }
  [[= replace]] int m4(this app2::widget& self, int a, dl::original_fn<^^app2::widget::m4> original) {
    return original(self, a);
  }
  [[= before]] void m5(this auto& self, int a) { self.total += a; }
  [[= after]] void m6(this app2::widget&, int, [[= result]] int& r) { r += 1; }
  [[= before]] void m7(this auto& self, int a) { self.total += a; }
  [[= after]] void m8(this app2::widget&, int, [[= result]] int& r) { r += 1; }
  [[= replace]] int m9(this app2::widget& self, int a, dl::original_fn<^^app2::widget::m9> original) {
    return original(self, a);
  }
  [[= before]] void set(this app2::widget&, int) {}
  [[= before]] void set(this app2::widget&, const std::string&) {}
  [[= after]] static void make(int, [[= result]] int& r) { r += 1; }
};

struct widget3 : dl::modify<^^app3::widget> {
  [[= before]] void m0(this auto& self, int a) { self.total += a; }
  [[= after]] void m1(this app3::widget&, int, [[= result]] int& r) { r += 1; }
  [[= before]] void m2(this auto& self, int a) { self.total += a; }
  [[= after]] void m3(this app3::widget&, int, [[= result]] int& r) { r += 1; }
  [[= replace]] int m4(this app3::widget& self, int a, dl::original_fn<^^app3::widget::m4> original) {
    return original(self, a);
  }
  [[= before]] void m5(this auto& self, int a) { self.total += a; }
  [[= after]] void m6(this app3::widget&, int, [[= result]] int& r) { r += 1; }
  [[= before]] void m7(this auto& self, int a) { self.total += a; }
  [[= after]] void m8(this app3::widget&, int, [[= result]] int& r) { r += 1; }
  [[= replace]] int m9(this app3::widget& self, int a, dl::original_fn<^^app3::widget::m9> original) {
    return original(self, a);
  }
  [[= before]] void set(this app3::widget&, int) {}
  [[= before]] void set(this app3::widget&, const std::string&) {}
  [[= after]] static void make(int, [[= result]] int& r) { r += 1; }
};

struct widget4 : dl::modify<^^app4::widget> {
  [[= before]] void m0(this auto& self, int a) { self.total += a; }
  [[= after]] void m1(this app4::widget&, int, [[= result]] int& r) { r += 1; }
  [[= before]] void m2(this auto& self, int a) { self.total += a; }
  [[= after]] void m3(this app4::widget&, int, [[= result]] int& r) { r += 1; }
  [[= replace]] int m4(this app4::widget& self, int a, dl::original_fn<^^app4::widget::m4> original) {
    return original(self, a);
  }
  [[= before]] void m5(this auto& self, int a) { self.total += a; }
  [[= after]] void m6(this app4::widget&, int, [[= result]] int& r) { r += 1; }
  [[= before]] void m7(this auto& self, int a) { self.total += a; }
  [[= after]] void m8(this app4::widget&, int, [[= result]] int& r) { r += 1; }
  [[= replace]] int m9(this app4::widget& self, int a, dl::original_fn<^^app4::widget::m9> original) {
    return original(self, a);
  }
  [[= before]] void set(this app4::widget&, int) {}
  [[= before]] void set(this app4::widget&, const std::string&) {}
  [[= after]] static void make(int, [[= result]] int& r) { r += 1; }
};

struct lib_hooks : dl::modify<^^lib> {
  [[= before]] static void f0(int) {}
  [[= before]] static void f1(int) {}
  [[= before]] static void f2(int) {}
  [[= before]] static void f3(int) {}
  [[= before]] static void f4(int) {}
  [[= before]] static void f5(int) {}
  [[= before]] static void f6(int) {}
  [[= before]] static void f7(int) {}
  [[= before]] static void f8(int) {}
  [[= before]] static void f9(int) {}
  [[= before]] static void f10(int) {}
  [[= before]] static void f11(int) {}
  [[= before]] static void f12(int) {}
  [[= before]] static void f13(int) {}
  [[= before]] static void f14(int) {}
  [[= before]] static void f15(int) {}
  [[= before]] static void f16(int) {}
  [[= before]] static void f17(int) {}
  [[= before]] static void f18(int) {}
  [[= before]] static void f19(int) {}
  [[= before]] static void f20(int) {}
  [[= before]] static void f21(int) {}
  [[= before]] static void f22(int) {}
  [[= before]] static void f23(int) {}
  [[= before]] static void f24(int) {}
  [[= before]] static void f25(int) {}
  [[= before]] static void f26(int) {}
  [[= before]] static void f27(int) {}
  [[= before]] static void f28(int) {}
  [[= before]] static void f29(int) {}
  [[= after]] static void name(int, [[= result]] std::string& s) { s += "!"; }
};

// layers: three more structs on the same targets
struct layer_a : dl::modify<^^lib> {
  [[= after]] static void f0(int, [[= result]] int& r) { r += 1; }
  [[= replace]] static int f1(int a, dl::original_fn<^^lib::f1> original) { return original(a) + 1; }
};
struct layer_b : dl::modify<^^lib> {
  [[= before]] static void f0(int) {}
  [[= after]] static void f1(int, [[= result]] int& r) { r += 2; }
};
struct layer_c : dl::modify<^^app0::widget> {
  [[= before]] void m0(this app0::widget&, int) {}
  [[= after]] void m0(this app0::widget&, int, [[= result]] int& r) { r += 3; }
};
} // namespace hooks

bool install_worst_case() {
  return dl::install<^^hooks, dummy_backend>();
}
