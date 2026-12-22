#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/pasture.hpp"
#include "sim/world.hpp"

namespace sim {
bool findBestGrassPatch(const Pasture& pasture, const Position& from, float minAmount,
                        Position& outCenter);
}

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

TEST_CASE("findNearestGrass skips depleted and sparse tiles") {
  sim::Pasture p;
  p.clear();
  p.setTileAmount(8, 8, 1.0f);
  p.setTileAmount(1, 1, 0.05f);
  p.setTileAmount(5, 5, 0.5f);

  sim::Position outCenter{};
  REQUIRE(sim::findNearestGrass(p, sim::Position{0.0f, 0.0f},
                                sim::kGrassSeekMinAmount, outCenter));
  const sim::Position expected = sim::tileCenter(5, 5);
  REQUIRE(outCenter.x == Catch::Approx(expected.x));
  REQUIRE(outCenter.z == Catch::Approx(expected.z));

  p.clear();
  REQUIRE_FALSE(sim::findNearestGrass(p, sim::Position{0.0f, 0.0f},
                                      sim::kGrassSeekMinAmount, outCenter));
  REQUIRE(outCenter.x == Catch::Approx(expected.x));
  REQUIRE(outCenter.z == Catch::Approx(expected.z));

  SECTION("a lone sparse tile is the fallback target") {
    p.clear();
    p.setTileAmount(8, 8, 0.02f);

    REQUIRE(sim::findNearestGrass(p, sim::Position{0.0f, 0.0f},
                                  sim::kGrassSeekMinAmount, outCenter));
    const sim::Position sparseExpected = sim::tileCenter(8, 8);
    REQUIRE(outCenter.x == Catch::Approx(sparseExpected.x));
    REQUIRE(outCenter.z == Catch::Approx(sparseExpected.z));

    p.clear();
    REQUIRE_FALSE(sim::findNearestGrass(p, sim::Position{0.0f, 0.0f},
                                        sim::kGrassSeekMinAmount, outCenter));
  }
}

TEST_CASE("findBestGrassPatch balances richness and proximity via 1/d law") {
  sim::Pasture p;
  p.clear();
  const sim::Position from{0.0f, 0.0f};
  sim::Position outCenter{-42.0f, -42.0f};

  REQUIRE_FALSE(sim::findBestGrassPatch(p, from, 0.05f, outCenter));
  REQUIRE(outCenter.x == Catch::Approx(-42.0f));
  REQUIRE(outCenter.z == Catch::Approx(-42.0f));

  // The closer tile wins despite holding only half as much grass.
  p.setTileAmount(5, 5, 0.5f);
  p.setTileAmount(0, 0, 1.0f);
  REQUIRE(sim::findBestGrassPatch(p, from, 0.05f, outCenter));
  const sim::Position nearCenter = sim::tileCenter(5, 5);
  REQUIRE(outCenter.x == Catch::Approx(nearCenter.x));
  REQUIRE(outCenter.z == Catch::Approx(nearCenter.z));

  // Reducing the nearby tile's richness makes the richer tile win.
  p.setTileAmount(5, 5, 0.1f);
  REQUIRE(sim::findBestGrassPatch(p, from, 0.05f, outCenter));
  const sim::Position richCenter = sim::tileCenter(0, 0);
  REQUIRE(outCenter.x == Catch::Approx(richCenter.x));
  REQUIRE(outCenter.z == Catch::Approx(richCenter.z));

  // Tiles at or below minAmount are not eligible targets.
  p.clear();
  p.setTileAmount(5, 5, 0.05f);
  outCenter = sim::Position{-42.0f, -42.0f};
  REQUIRE_FALSE(sim::findBestGrassPatch(p, from, 0.05f, outCenter));
  REQUIRE(outCenter.x == Catch::Approx(-42.0f));
  REQUIRE(outCenter.z == Catch::Approx(-42.0f));
}

TEST_CASE("world exposes a full pasture and clearGrass finishes the level") {
  sim::World world;
  
  // Fresh world should have a full pasture (100 tiles at 1.0 each).
  REQUIRE(world.pasture().totalRemaining() == Catch::Approx(100.0f));
  
  const float moneyBefore = world.money();
  
  // Clear grass and update to trigger level completion.
  world.clearGrass();
  world.update(0.1f);
  world.confirm();
  
  // Money should increase (payout) and level should advance to 2.
  REQUIRE(world.money() > moneyBefore);
  REQUIRE(world.level() == 2);
}

TEST_CASE("clearing grass through the pasture pays out once") {
  sim::World world;
  world.pasture().clear();
  const float before = world.money();

  world.update(0.1f);
  world.confirm();

  REQUIRE(world.money() > before);
  REQUIRE(world.level() == 2);
}

TEST_CASE("sheep graze the tile they stand on") {
  sim::World world;
  world.startLevel(1);
  world.addMoney(50.0f);
  world.buySheep(1);

  for (auto [e, sheep, pos] : world.registry().view<sim::Sheep, sim::Position>().each()) {
    (void)e;
    (void)sheep;
    pos.x = -9.0f;
    pos.z = -9.0f;
  }

  world.setCursor(100.0f, 100.0f);
  world.update(1.0f);

  REQUIRE(world.pasture().totalRemaining() < 100.0f);
  REQUIRE(world.grassQuota() < 100.0f);
}

TEST_CASE("grassQuota never goes negative") {
  sim::World world;
  world.addMoney(1000.0f);
  for (int i = 0; i < 20; ++i) {
    world.buySheep(1);
  }

  for (int i = 0; i < 10; ++i) {
    world.update(5.0f);
    REQUIRE(world.grassQuota() >= 0.0f);
  }

  world.clearGrass();
  REQUIRE(world.grassQuota() == Catch::Approx(0.0f));
}

TEST_CASE("level completion uses the 0.01 pasture threshold") {
  sim::World world;
  world.pasture().clear();
  world.pasture().setTileAmount(3, 3, 0.005f);
  REQUIRE(world.levelComplete());

  world.pasture().setTileAmount(3, 3, 0.5f);
  REQUIRE_FALSE(world.levelComplete());
  REQUIRE(world.grassQuota() == Catch::Approx(0.5f));
}
