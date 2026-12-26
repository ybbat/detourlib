#include <meta>
#include <optional>

#include "snitch.hpp"

#include <dl/detail/compat.hpp>
#include <dl/detail/lookup.hpp>

#include "dl/detail/reading.hpp"
#include "dl/hook.hpp"

namespace lookup {
using namespace dl::annotations;
using dl::detail::same_named;
using dl::detail::shape;

namespace target {
  struct arg {};
  struct widget {
    widget();
    void operator+(int);
    void add(int);
    int add(int, bool);
    void read(int);
    void read(int) const;
    void member(int);
    static void make(int);
    static void reset(int);
    void cref(arg);
    void ref(arg);
    void rvalue(arg);
    void out(arg&);
    void pick(int);
    void pick(const int&);
    int data;
    void get(int);
  };
  void flush(int);
} // namespace target

struct hooks : dl::modify<^^target::widget> {
  [[= after]] void add(this target::widget& self, int, [[= result]] int, bool);
  [[= before]] void read(this const target::widget& self, int);
  [[= before]] static void make(int);
  [[= before]] void reset(this target::widget& self, int);
  [[= before]] static void member(int);
  [[= before]] void cref(this target::widget& self, const target::arg&);
  [[= before]] void ref(this target::widget& self, target::arg&);
  [[= before]] void rvalue(this target::widget& self, const target::arg&&);
  [[= before]] void out(this target::widget& self, const target::arg&);
  [[= before]] void pick(this target::widget& self, const int&);
  [[= before]] void missing(this target::widget& self);
  [[= before]] void data(this target::widget& self);
  [[= before]] void get(this auto& self, int);
};

struct free_hooks : dl::modify<^^target> {
  [[= before]] static void flush(int);
};

consteval auto target_of(const shape& hook) -> std::optional<std::meta::info> {
  auto fn = std::meta::has_template_arguments(hook.fn) ? template_of(hook.fn) : hook.fn;
  return dl::detail::target_of(hook, same_named(hook.where, identifier_of(fn)));
}

TEST_CASE("target_of finds correct function for hook") {
  // Note we can't directly reference the correct overload so use same_named with an index, e.g.
  // same_named(^^target::widget, "add")[1] is the second instance of add (the one with two arguments)
  CONSTEVAL_CHECK(target_of(shape(^^hooks::add)) == same_named(^^target::widget, "add")[1]);
  CONSTEVAL_CHECK(target_of(shape(^^hooks::read)) == same_named(^^target::widget, "read")[1]);
  CONSTEVAL_CHECK(target_of(shape(^^hooks::make)) == ^^target::widget::make);
  CONSTEVAL_CHECK(target_of(shape(^^hooks::cref)) == ^^target::widget::cref);
  CONSTEVAL_CHECK(target_of(shape(^^free_hooks::flush)) == ^^target::flush);
  CONSTEVAL_CHECK(target_of(shape(substitute(^^hooks::get, {
                                                               ^^target::widget}))) == ^^target::widget::get);
}

TEST_CASE("target_of returns nothing if none or multiple functions fit the hook") {
  CONSTEVAL_CHECK(!target_of(shape(^^hooks::reset)));
  CONSTEVAL_CHECK(!target_of(shape(^^hooks::member)));
  CONSTEVAL_CHECK(!target_of(shape(^^hooks::ref)));
  CONSTEVAL_CHECK(!target_of(shape(^^hooks::rvalue)));
  CONSTEVAL_CHECK(!target_of(shape(^^hooks::out)));
  CONSTEVAL_CHECK(!target_of(shape(^^hooks::pick)));
  CONSTEVAL_CHECK(!target_of(shape(^^hooks::missing)));
  CONSTEVAL_CHECK(!target_of(shape(^^hooks::data)));
}

} // namespace lookup
