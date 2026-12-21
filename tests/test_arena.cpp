#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include "sim/arena.hpp"

TEST_CASE("clampToArena keeps positions inside the arena") {
  const sim::Position clamped = sim::clampToArena(sim::Position{15.0f, -20.0f});
  REQUIRE(clamped.x == Catch::Approx(10.0f));
  REQUIRE(clamped.z == Catch::Approx(-10.0f));

  const sim::Position inside = sim::clampToArena(sim::Position{3.0f, 4.0f});
  REQUIRE(inside.x == Catch::Approx(3.0f));
  REQUIRE(inside.z == Catch::Approx(4.0f));

  REQUIRE(sim::isInsideArena(sim::Position{10.0f, 10.0f}));
  REQUIRE_FALSE(sim::isInsideArena(sim::Position{10.1f, 0.0f}));
}
