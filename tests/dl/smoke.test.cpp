#include "snitch.hpp"

#include <dl/dl.hpp>

TEST_CASE("reflection is enabled") {
  CONSTEVAL_CHECK(^^dl != ^^int);
}
