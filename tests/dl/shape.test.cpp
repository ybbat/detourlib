#include <meta>
#include <optional>
#include <string_view>
#include <vector>

#include "snitch.hpp"

#include <dl/dl.hpp>

#include "dl/detail/types.hpp"

namespace shapes {
using namespace std::meta;

using namespace dl::annotations;
using dl::detail::shape_of;

consteval auto types_of(const std::vector<dl::detail::parameter>& ps) -> std::vector<std::meta::info> {
  std::vector<std::meta::info> out;
  out.reserve(ps.size());
  for (auto p : ps)
    out.push_back(type_of(p));
  return out;
}

consteval auto param_type(std::optional<dl::detail::parameter> p) -> std::meta::info {
  return p ? type_of(*p) : std::meta::info{};
}
consteval auto param_name(std::optional<dl::detail::parameter> p) -> std::string_view {
  return p ? identifier_of(*p) : "";
}

namespace target {
  struct widget {
    bool add(int id, bool quiet);
    int size() const;
    int take(int) &&;
    int with_self(this widget& self, int);
  };
  bool flush(int);
} // namespace target

struct widget : dl::modify<^^target::widget> {
  [[= after]] void add(this target::widget& self, int id, bool quiet, [[= result]] bool added);
  [[= before]] void size(this const target::widget& self);
};
struct free_fns : dl::modify<^^target> {
  [[= replace]] static bool flush(int n) { return n != 0; }
};
struct replaced : dl::modify<^^target::widget> {
  [[= replace]] bool
  add(this target::widget& self, int id, dl::original_fn<^^target::widget::add> original, bool quiet) {
    return original(self, id, quiet);
  }
};

TEST_CASE("shape_of reads when") {
  CONSTEVAL_CHECK(shape_of(^^widget::add).when == after);
  CONSTEVAL_CHECK(shape_of(^^widget::size).when == before);
  CONSTEVAL_CHECK(shape_of(^^free_fns::flush).when == replace);
}

TEST_CASE("shape_of finds self") {
  CONSTEVAL_CHECK(param_type(shape_of(^^widget::add).self) == ^^target::widget&);
  CONSTEVAL_CHECK(param_type(shape_of(^^widget::size).self) == ^^const target::widget&);
  CONSTEVAL_CHECK(!shape_of(^^free_fns::flush).self);
}

TEST_CASE("shape_of finds [[=result]]") {
  CONSTEVAL_CHECK(param_name(shape_of(^^widget::add).result) == "added");
  CONSTEVAL_CHECK(!shape_of(^^widget::size).result);
}

TEST_CASE("shape_of extracts the remaining args correctly") {
  CONSTEVAL_CHECK(types_of(shape_of(^^widget::add).args) == std::vector<std::meta::info>{^^int, ^^bool});
  CONSTEVAL_CHECK(types_of(shape_of(^^widget::size).args) == std::vector<std::meta::info>{});
  CONSTEVAL_CHECK(types_of(shape_of(^^free_fns::flush).args) == std::vector<std::meta::info>{^^int});
}

struct short_form : dl::modify<^^target::widget> {
  [[= replace]] int size(this const target::widget& self, dl::original_fn<^^target::widget::size> original) {
    return original(self);
  }
};

TEST_CASE("original_fn calls the target as a free function") {
  using dl::detail::original;
  CONSTEVAL_CHECK(dealias(^^dl::original_fn<^^target::widget::add>) == ^^original<bool, target::widget&, int, bool>);
  CONSTEVAL_CHECK(dealias(^^dl::original_fn<^^target::widget::size>) == ^^original<int, const target::widget&>);
  CONSTEVAL_CHECK(dealias(^^dl::original_fn<^^target::widget::take>) == ^^original<int, target::widget&&, int>);
  CONSTEVAL_CHECK(dealias(^^dl::original_fn<^^target::flush>) == ^^original<bool, int>);
  CONSTEVAL_CHECK(dealias(^^dl::original_fn<^^target::widget::with_self>) == ^^original<int, target::widget&, int>);
}

TEST_CASE("shape_of finds original") {
  CONSTEVAL_CHECK(param_name(shape_of(^^replaced::add).original) == "original");
  CONSTEVAL_CHECK(types_of(shape_of(^^replaced::add).args) == std::vector<std::meta::info>{^^int, ^^bool});
  CONSTEVAL_CHECK(param_name(shape_of(^^short_form::size).original) == "original");
  CONSTEVAL_CHECK(!shape_of(^^free_fns::flush).original);
}

} // namespace shapes
