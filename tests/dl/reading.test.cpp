#include <meta>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

#include "snitch.hpp"

#include <dl/detail/reading.hpp>
#include <dl/hook.hpp>

namespace reading {
using namespace dl::annotations;
using namespace dl::detail;
using std::meta::info;
using hook_structs = std::vector<info>;
using hooks = std::vector<info>;

namespace target {
  struct widget {
    bool add(int id, bool quiet);
    int size() const;
  };
  bool flush(int);
  template <typename>
  struct a_template {};
} // namespace target

namespace kinds {
  struct direct : dl::modify<^^target> {};
  struct after_other_base : target::widget, dl::modify<^^target> {};
  struct other_template_base : target::a_template<int> {};
  struct no_modify_base {};
  struct declared_only;
  struct derived : direct {};
  template <typename>
  struct generic : dl::modify<^^target> {};
  using alias = direct;
} // namespace kinds

TEST_CASE("modify_base takes a modify<...> base specifier") {
  constexpr auto access = std::meta::access_context::unchecked();
  CONSTEVAL_CHECK(is_modify_base(bases_of(^^kinds::direct, access)[0]));
  CONSTEVAL_CHECK(is_modify_base(bases_of(^^kinds::after_other_base, access)[1]));
  CONSTEVAL_CHECK(!is_modify_base(bases_of(^^kinds::after_other_base, access)[0]));
  CONSTEVAL_CHECK(!is_modify_base(bases_of(^^kinds::other_template_base, access)[0]));
  CONSTEVAL_CHECK(!is_modify_base(^^dl::modify<^^target>));
}

TEST_CASE("hook_struct takes a complete class with its own modify base") {
  CONSTEVAL_CHECK(dl::detail::has_modify_base(^^kinds::direct));
  CONSTEVAL_CHECK(dl::detail::has_modify_base(^^kinds::after_other_base));
  CONSTEVAL_CHECK(!dl::detail::has_modify_base(^^kinds::no_modify_base));
  CONSTEVAL_CHECK(!dl::detail::has_modify_base(^^kinds::declared_only));
  CONSTEVAL_CHECK(!dl::detail::has_modify_base(^^kinds::derived));
  CONSTEVAL_CHECK(!dl::detail::has_modify_base(^^kinds::generic));
  CONSTEVAL_CHECK(!dl::detail::has_modify_base(^^kinds::alias));
}

constexpr auto later = after;
struct annotated : dl::modify<^^target::widget> {
  [[= dl::after]] void member(this const target::widget&) {}
  [[= before]] static void static_member(int) {}
  [[= later]] static void through_variable(int) {}
  void unannotated() {}
  [[= 1]] void other_annotation() {}
  [[= before]][[= after]] void multiple() {}
  template <typename T>
  [[= replace]] static void generic(T) {}
};

TEST_CASE("hook takes a function with a when annotation") {
  CONSTEVAL_CHECK(is_hook(^^annotated::member));
  CONSTEVAL_CHECK(is_hook(^^annotated::static_member));
  CONSTEVAL_CHECK(is_hook(^^annotated::through_variable));
  CONSTEVAL_CHECK(!is_hook(^^annotated::unannotated));
  CONSTEVAL_CHECK(!is_hook(^^annotated::other_annotation));
  CONSTEVAL_CHECK(!is_hook(^^annotated::multiple));
  CONSTEVAL_CHECK(!is_hook(^^annotated::generic));
}

namespace finds_nested {
  struct widget : dl::modify<^^target::widget> {};
  struct plain {}; // not a hook struct
  namespace inner {
    struct free_fns : dl::modify<^^target> {};
  } // namespace inner
  namespace {
    struct internal : dl::modify<^^target> {};
  } // namespace
  inline namespace v1 {
    struct versioned : dl::modify<^^target> {};
  } // namespace v1
} // namespace finds_nested

TEST_CASE("hook_structs_of finds all expected hook_structs in a namespace") {
  CONSTEVAL_CHECK(hook_structs_of(^^finds_nested) == hook_structs{^^finds_nested::widget,
                                                                  ^^finds_nested::inner::free_fns,
                                                                  ^^finds_nested::internal, ^^finds_nested::versioned});
}

namespace skips_classes {
  struct outer : dl::modify<^^target> {
    struct nested : dl::modify<^^target::widget> {};
  };
} // namespace skips_classes

TEST_CASE("hook_structs_of doesn't search inside classes") {
  CONSTEVAL_CHECK(hook_structs_of(^^skips_classes) == hook_structs{^^skips_classes::outer});
}

namespace elsewhere {
  struct free_fns : dl::modify<^^target> {};
} // namespace elsewhere

namespace skips_aliases {
  struct widget : dl::modify<^^target::widget> {};
  using widget_alias = widget;
  namespace inner {
    struct free_fns : dl::modify<^^target> {};
  } // namespace inner
  namespace again = inner;
  namespace outside = elsewhere;
} // namespace skips_aliases

TEST_CASE("hook_structs_of skips aliases") {
  CONSTEVAL_CHECK(hook_structs_of(^^skips_aliases) ==
                  hook_structs{^^skips_aliases::widget, ^^skips_aliases::inner::free_fns});
}

TEST_CASE("scope_of reads modify's argument") {
  CONSTEVAL_CHECK(scope_of(^^finds_nested::widget) == ^^target::widget);
  CONSTEVAL_CHECK(scope_of(^^finds_nested::inner::free_fns) == ^^target);
}

struct members : dl::modify<^^target::widget> {
  [[= dl::after]] void member(this const target::widget&) {}
  [[= before]] static void static_member(int) {}
  [[= before]] void templated(this auto&) {}
  struct nested : dl::modify<^^target::widget> {
    [[= after]] static void in_nested(int) {}
  };

private:
  [[= after]] static void hidden(int) {}

public:
  static constexpr auto hidden_reflection = ^^hidden; // needed so we can check equality
};

TEST_CASE("hooks_of_hs lists finds a hook_struct's hooks") {
  constexpr auto expected_templated = substitute(^^members::templated, {
                                                                           ^^target::widget});
  CONSTEVAL_CHECK(hooks_of_hs(^^members) ==
                  hooks{^^members::member, ^^members::static_member, expected_templated, members::hidden_reflection});
}

consteval auto types_of(const std::span<const info>& ps) -> std::vector<std::meta::info> {
  std::vector<std::meta::info> out;
  out.reserve(ps.size());
  for (auto p : ps)
    out.push_back(type_of(std::meta::info(p)));
  return out;
}
consteval auto param_type(std::optional<info> p) -> std::meta::info {
  return p ? type_of(std::meta::info(*p)) : std::meta::info{};
}
consteval auto param_name(std::optional<info> p) -> std::string_view {
  return p ? identifier_of(std::meta::info(*p)) : "";
}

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

TEST_CASE("shape constructor reads when") {
  CONSTEVAL_CHECK(shape(^^widget::add).when == after);
  CONSTEVAL_CHECK(shape(^^free_fns::flush).when == replace);
}

TEST_CASE("shape constructor finds self") {
  CONSTEVAL_CHECK(param_type(shape(^^widget::add).self) == ^^target::widget&);
  CONSTEVAL_CHECK(param_type(shape(^^widget::size).self) == ^^const target::widget&);
  CONSTEVAL_CHECK(!shape(^^free_fns::flush).self);
}

TEST_CASE("shape constructor finds [[=result]]") {
  CONSTEVAL_CHECK(param_name(shape(^^widget::add).result) == "added");
  CONSTEVAL_CHECK(!shape(^^widget::size).result);
}

TEST_CASE("shape constructor finds original") {
  CONSTEVAL_CHECK(param_name(shape(^^replaced::add).original) == "original");
  CONSTEVAL_CHECK(!shape(^^free_fns::flush).original);
}

TEST_CASE("shape constructor's populates args") {
  CONSTEVAL_CHECK(types_of(shape(^^widget::add).args) == std::vector{^^int, ^^bool});
  CONSTEVAL_CHECK(types_of(shape(^^replaced::add).args) == std::vector{^^int, ^^bool});
  CONSTEVAL_CHECK(types_of(shape(^^widget::size).args).empty());
}

} // namespace reading
