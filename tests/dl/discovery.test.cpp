#include <vector>

#include "snitch.hpp"

#include <dl/dl.hpp>

#include "dl/detail/types.hpp"

namespace discovery {
using namespace dl::annotations;
using dl::detail::hook;
using dl::detail::hook_struct;
using dl::detail::hook_structs_of;
using dl::detail::hooks_of;
using dl::detail::scope_;
using dl::detail::scope_of;
using hook_structs = std::vector<hook_struct>;
using hooks = std::vector<hook>;

namespace target {
  struct widget {
    int size() const;
  };
  bool flush(int);
} // namespace target

// --- hook_structs_of ---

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
    struct versioned : dl::modify<^^target> {}; // once, though finds_nested::versioned also names it
  } // namespace v1
} // namespace finds_nested

TEST_CASE("hook_structs_of searches nested, anonymous and inline namespaces, in declaration order") {
  CONSTEVAL_CHECK(hook_structs_of(^^finds_nested) == hook_structs{^^finds_nested::widget,
                                                                  ^^finds_nested::inner::free_fns,
                                                                  ^^finds_nested::internal, ^^finds_nested::versioned});
}

namespace empty {}

TEST_CASE("hook_structs_of finds nothing in a namespace without hook structs") {
  CONSTEVAL_CHECK(hook_structs_of(^^empty) == hook_structs{});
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
  using widget_alias = widget; // would find widget twice
  namespace inner {
    struct free_fns : dl::modify<^^target> {};
  } // namespace inner
  namespace again = inner;       // would find inner::free_fns twice
  namespace outside = elsewhere; // would reach outside skips_aliases
} // namespace skips_aliases

TEST_CASE("hook_structs_of skips type and namespace aliases") {
  CONSTEVAL_CHECK(hook_structs_of(^^skips_aliases) ==
                  hook_structs{^^skips_aliases::widget, ^^skips_aliases::inner::free_fns});
}

// --- scope_of ---

namespace scopes {
  template <typename>
  struct base {};
  struct of_class : dl::modify<^^target::widget> {};
  struct of_namespace : dl::modify<^^target> {};
  struct after_other_base : base<int>, dl::modify<^^target> {};
} // namespace scopes

TEST_CASE("scope_of reads modify's argument") {
  CONSTEVAL_CHECK(scope_of(^^scopes::of_class) == scope_(^^target::widget));
  CONSTEVAL_CHECK(scope_of(^^scopes::of_namespace) == scope_(^^target));
  CONSTEVAL_CHECK(scope_of(^^scopes::after_other_base) == scope_(^^target));
}

// --- hooks_of ---

struct members : dl::modify<^^target::widget> {
  [[= after]] void member(this const target::widget&) {}
  void helper() {}
  [[= before]] static void static_member(int) {}
  struct nested : dl::modify<^^target::widget> {
    [[= after]] static void in_nested(int) {}
  };
};

TEST_CASE("hooks_of lists a hook struct's own hooks, in declaration order") {
  CONSTEVAL_CHECK(hooks_of(^^members) == hooks{^^members::member, ^^members::static_member});
}

struct private_hooks : dl::modify<^^target> {
private:
  [[= after]] static void hidden(int) {}

public:
  static constexpr auto hidden_reflection = ^^hidden; // required so we can check equality
};
TEST_CASE("hooks_of lists private hooks") {
  CONSTEVAL_CHECK(hooks_of(^^private_hooks) == hooks{private_hooks::hidden_reflection});
}

} // namespace discovery
