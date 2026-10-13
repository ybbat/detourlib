#include <meta>
#include <optional>
#include <type_traits>

#include "snitch.hpp"

#include <dl/dl.hpp>

#include "utils.hpp"

namespace types {
using namespace dl::annotations;
using dl::detail::class_;
using dl::detail::hook;
using dl::detail::hook_struct;
using dl::detail::modify_base;
using dl::detail::namespace_;
using dl::detail::scope_;
using dl::testing::converts;
using dl::testing::is;

namespace ns {
  struct a_class {
    void a_member();
  };
  struct a_class2 {
    void a_member();
  };
  struct incomplete;
  union a_union {};
  enum an_enum {};
  using an_alias = a_class;
  template <typename>
  struct a_template {};
  void a_function();
  int a_variable;
} // namespace ns
namespace ns_alias = ns;

TEST_CASE("reflection converts from info with check, and back to original info") {
  CONSTEVAL_CHECK(converts<namespace_, ^^ns>);
  CONSTEVAL_CHECK(!converts<namespace_, ^^ns::a_class>);
  CONSTEVAL_CHECK(std::meta::info(namespace_(^^ns)) == ^^ns);
  CONSTEVAL_CHECK(namespace_(^^ns) == namespace_(^^ns));
  CONSTEVAL_CHECK(class_(^^ns::a_class) != class_(^^ns::incomplete));
  CONSTEVAL_CHECK(class_(^^ns::a_class) != class_(^^ns::a_class2));
}

TEST_CASE("reflection::try_from returns an optional containing result if valid otherwise nullopt") {
  CONSTEVAL_CHECK(class_::try_from(^^ns::a_class) == std::optional(class_(^^ns::a_class)));
  CONSTEVAL_CHECK(class_::try_from(^^ns) == std::nullopt);
}

TEST_CASE("a subkind converts to its kind, not the other way") {
  CONSTEVAL_CHECK(std::is_convertible_v<hook_struct, class_>);
  CONSTEVAL_CHECK(!std::is_convertible_v<class_, hook_struct>);
}

namespace hook_structs {
  struct direct : dl::modify<^^ns> {};
  struct after_other_base : ns::a_class, dl::modify<^^ns> {};
  struct no_modify_base {};
  struct declared_only;
  struct derived : direct {};
  template <typename>
  struct generic : dl::modify<^^ns> {};
  struct other_template_base : ns::a_template<int> {};
  using alias = direct;
} // namespace hook_structs

TEST_CASE("modify_base takes a modify<...> base specifier") {
  constexpr auto access = std::meta::access_context::unchecked();
  CONSTEVAL_CHECK(is<modify_base>(bases_of(^^hook_structs::direct, access)[0]));
  CONSTEVAL_CHECK(is<modify_base>(bases_of(^^hook_structs::after_other_base, access)[1]));
  CONSTEVAL_CHECK(!is<modify_base>(bases_of(^^hook_structs::after_other_base, access)[0]));
  CONSTEVAL_CHECK(!is<modify_base>(^^dl::modify<^^ns>));
}

TEST_CASE("hook_struct takes a complete class with its own modify base") {
  CONSTEVAL_CHECK(is<hook_struct>(^^hook_structs::direct));
  CONSTEVAL_CHECK(is<hook_struct>(^^hook_structs::after_other_base));
  CONSTEVAL_CHECK(!is<hook_struct>(^^hook_structs::no_modify_base));
  CONSTEVAL_CHECK(!is<hook_struct>(^^hook_structs::declared_only));
  CONSTEVAL_CHECK(!is<hook_struct>(^^hook_structs::derived));
  CONSTEVAL_CHECK(!is<hook_struct>(^^hook_structs::generic));
  CONSTEVAL_CHECK(!is<hook_struct>(^^hook_structs::other_template_base));
  CONSTEVAL_CHECK(!is<hook_struct>(^^hook_structs::alias));
}

constexpr auto later = after;
struct hooks : dl::modify<^^ns::a_class> {
  [[= after]] void member(this const ns::a_class&) {}
  [[= before]] static void static_member(int) {}
  [[= later]] static void through_variable(int) {}

  void unannotated() {}
  [[= 1]] void other_annotation() {}
  [[= after]] int data_member;
  [[= after]] static constexpr auto lambda_variable = [](int) {};
  struct[[= after]] nested_type {};
  template <typename T>
  [[= replace]] static void generic(T) {} // can't read a template's annotations
};

TEST_CASE("hook takes a function with a when annotation") {
  CONSTEVAL_CHECK(is<hook>(^^hooks::member));
  CONSTEVAL_CHECK(is<hook>(^^hooks::static_member));
  CONSTEVAL_CHECK(is<hook>(^^hooks::through_variable));
  CONSTEVAL_CHECK(!is<hook>(^^hooks::unannotated));
  CONSTEVAL_CHECK(!is<hook>(^^hooks::other_annotation));
  CONSTEVAL_CHECK(!is<hook>(^^hooks::data_member));
  CONSTEVAL_CHECK(!is<hook>(^^hooks::lambda_variable));
  CONSTEVAL_CHECK(!is<hook>(^^hooks::nested_type));
  CONSTEVAL_CHECK(!is<hook>(^^hooks::generic));
}

} // namespace types
