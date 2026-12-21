#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/pasture.hpp"
#include "sim/world.hpp"

TEST_CASE("pasture starts full and maps world coordinates to tiles") {
  sim::Pasture p;
  REQUIRE(p.totalRemaining() == Catch::Approx(100.0f));

  // Tile index mapping across the [-10, 10] arena.
  REQUIRE(sim::Pasture::tileCoord(-10.0f) == 0);
  REQUIRE(sim::Pasture::tileCoord(0.0f) == 5);
  REQUIRE(sim::Pasture::tileCoord(10.0f) == 9);

  // Out-of-range coordinates clamp instead of running off the grid.
  REQUIRE(sim::Pasture::tileCoord(-100.0f) == 0);

  p.setTileAmount(0, 0, 0.25f);
  REQUIRE(p.amountAt(-9.0f, -9.0f) == Catch::Approx(0.25f));

  p.clear();
  REQUIRE(p.depleted());

  p.reset(3.0f);
  REQUIRE(p.capacity == Catch::Approx(3.0f));
  REQUIRE(p.totalUnits() == Catch::Approx(300.0f));

  const sim::Position c = sim::tileCenter(0, 0);
  REQUIRE(c.x == Catch::Approx(-9.0f));
  REQUIRE(c.z == Catch::Approx(-9.0f));
}

TEST_CASE("grazing reduces only the tile under the sheep") {
  sim::Pasture p;
  p.reset(2.0f);

  REQUIRE(p.graze(-9.0f, -9.0f, 1.0f) == Catch::Approx(1.0f));
  REQUIRE(p.tileAmount(0, 0) == Catch::Approx(0.5f));
  REQUIRE(p.tileAmount(1, 0) == Catch::Approx(1.0f));

  REQUIRE(p.graze(-9.0f, -9.0f, 10.0f) == Catch::Approx(1.0f));
  REQUIRE(p.tileAmount(0, 0) == Catch::Approx(0.0f));

  REQUIRE(p.graze(-9.0f, -9.0f, -1.0f) == Catch::Approx(0.0f));
}

TEST_CASE("world exposes a full pasture and clearGrass finishes the level") {
  sim::World world;
  
  // Fresh world should have a full pasture (100 tiles at 1.0 each).
  REQUIRE(world.pasture().totalRemaining() == Catch::Approx(100.0f));
  
  const float moneyBefore = world.money();
  
  // Clear grass and update to trigger level completion.
  world.clearGrass();
  world.update(0.1f);
  
  // Money should increase (payout) and level should advance to 2.
  REQUIRE(world.money() > moneyBefore);
  REQUIRE(world.level() == 2);
}
