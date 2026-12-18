#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/components.hpp"
#include "sim/world.hpp"

TEST_CASE("World starts a level with a grass quota", "[sim]") {
  sim::World world;
  world.startLevel(1);

  REQUIRE(world.level() == 1);
  REQUIRE(world.grassQuota() > 0.0f);
  REQUIRE_FALSE(world.levelComplete());
}

TEST_CASE("Buying sheep grows the flock", "[sim]") {
  sim::World world;
  world.startLevel(1);

  REQUIRE(world.sheepCount() == 0);
  world.buySheep(1);
  world.buySheep(1);

  REQUIRE(world.sheepCount() == 2);
  REQUIRE(world.sheepCountOfTier(1) == 2);
}

TEST_CASE("Ten tier-1 sheep merge into one tier-2 sheep", "[sim]") {
  sim::World world;
  world.startLevel(1);

  for (int i = 0; i < 10; ++i) world.buySheep(1);
  world.update(0.001f);

  REQUIRE(world.sheepCountOfTier(1) == 0);
  REQUIRE(world.sheepCountOfTier(2) == 1);
}

TEST_CASE("Tier N grazes at 2^(N-1) speed", "[sim]") {
  sim::World world;
  world.startLevel(1);
  world.buySheep(3);

  const auto& reg = world.registry();
  float speed = 0.0f;
  for (const auto [e, sheep] : reg.view<const sim::Sheep>()) {
    (void)e;
    speed = sheep.grazeSpeed;
  }

  REQUIRE(speed == Catch::Approx(4.0f));
}

TEST_CASE("Wolves spawn from level 3 onward", "[sim]") {
  sim::World world;

  world.startLevel(2);
  REQUIRE(world.wolfCount() == 0);

  world.startLevel(3);
  REQUIRE(world.wolfCount() == 1);

  world.startLevel(5);
  REQUIRE(world.wolfCount() == 3);
}
