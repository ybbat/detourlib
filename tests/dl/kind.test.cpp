#include <meta>
#include <optional>

#include "snitch.hpp"

#include <dl/detail/kind.hpp>

#include "utils.hpp"

namespace kinds {
using dl::detail::class_;
using dl::detail::function;
using dl::detail::kind;
using dl::detail::namespace_;
using dl::detail::parameter;
using dl_test::converts;
using dl_test::is;

namespace ns {
  struct a_class {};
  struct incomplete;
  void unary(int a);
  void unary2(int a);
  void binary(int a, int b);
} // namespace ns

struct unary_function : kind<unary_function> {
  using kind::kind;
  static constexpr auto expected = "expected a function with one parameter";
  // unary_function is a function so check takes a function instead of a generic info
  static consteval auto check(function f) -> bool { return std::meta::parameters_of(f).size() == 1; }
};

TEST_CASE("a kind converts to and from info if its check passes") {
  CONSTEVAL_CHECK(converts<namespace_, ^^ns>);
  CONSTEVAL_CHECK(!converts<namespace_, ^^ns::a_class>);
  CONSTEVAL_CHECK(std::meta::info(namespace_(^^ns)) == ^^ns);
}

TEST_CASE("try_from returns expected/nullopt if check does/doesn't pass") {
  CONSTEVAL_CHECK(class_::try_from(^^ns::a_class) == std::optional(class_(^^ns::a_class)));
  CONSTEVAL_CHECK(class_::try_from(^^ns) == std::nullopt);
}

TEST_CASE("a subkind takes what its parent and its own check both take") {
  CONSTEVAL_CHECK(is<unary_function>(^^ns::unary));
  CONSTEVAL_CHECK(!is<unary_function>(^^ns::binary));
}

struct parent_decides : kind<parent_decides> {
  using kind::kind;
  static constexpr auto expected = "expected a function";
  // throw (compile time so would fail to compile) so we know it doesn't get called if the function (parent) check fails
  static consteval auto check(function) -> bool { throw "uh oh"; }
};

// if this fails to compile we know that it skips the function check and reaches the throw inside parent_decides check
// (or that it does subkind checks after parent check fails which would also be incorrect)
TEST_CASE("a subkind's check only sees what its parent took") {
  CONSTEVAL_CHECK(!is<parent_decides>(^^ns::a_class));
}

// GCC had an issue with this with bare infos so thought a test would be useful
// this is why we have owner as a member so it gets compared automatically when doing ==
TEST_CASE("parameters of different functions are different") {
  constexpr auto a = parameter(std::meta::parameters_of(^^ns::unary)[0]);
  constexpr auto b = parameter(std::meta::parameters_of(^^ns::unary2)[0]);
  CONSTEVAL_CHECK(a != b);
  CONSTEVAL_CHECK(a == parameter(std::meta::parameters_of(^^ns::unary)[0]));
}

TEST_CASE("error_of correctly sees and represents a mismatch") {
  CONSTEVAL_CHECK(dl::detail::error_of<class_>(^^ns::a_class).empty());
  CONSTEVAL_CHECK(dl::detail::error_of<class_>(^^int) == "expected a class type (aliases not allowed), got int");
}

} // namespace kinds
