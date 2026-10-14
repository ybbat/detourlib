#include <meta>

#include "snitch.hpp"

#include <dl/detail/original.hpp>
#include <dl/hook.hpp> // IWYU pragma: keep (logic is in detail/original.hpp but the original_fn symbol is public facing so in hook.hpp)

namespace originals {
using dl::detail::original;

namespace target {
  struct widget {
    bool add(int id, bool quiet);
    int size() const;
    int take(int) &&;
    int with_self(this widget& self, int);
  };
  bool flush(int);
} // namespace target

TEST_CASE("original_fn is the target as a free function") {
  CONSTEVAL_CHECK(dealias(^^dl::original_fn<^^target::widget::add>) == ^^original<bool, target::widget&, int, bool>);
  CONSTEVAL_CHECK(dealias(^^dl::original_fn<^^target::widget::size>) == ^^original<int, const target::widget&>);
  CONSTEVAL_CHECK(dealias(^^dl::original_fn<^^target::widget::take>) == ^^original<int, target::widget&&, int>);
  CONSTEVAL_CHECK(dealias(^^dl::original_fn<^^target::flush>) == ^^original<bool, int>);
  CONSTEVAL_CHECK(dealias(^^dl::original_fn<^^target::widget::with_self>) == ^^original<int, target::widget&, int>);
}

// TODO: verify that calling original has no extra runtime cost?

} // namespace originals
