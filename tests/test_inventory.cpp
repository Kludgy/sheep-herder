#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/components.hpp"

TEST_CASE("flock counts are indexed by tier") {
  sim::FlockCounts c{};
  REQUIRE(c.size() == 25u);
  REQUIRE(c[sim::kMaxSheepTier] == 0);
}
