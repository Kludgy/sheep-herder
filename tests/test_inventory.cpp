#include <vector>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/components.hpp"
#include "sim/flock_inventory.hpp"
#include "sim/world.hpp"

TEST_CASE("flock counts are indexed by tier") {
  sim::FlockCounts c{};
  REQUIRE(c.size() == 25u);
  REQUIRE(c[sim::kMaxSheepTier] == 0);
}

TEST_CASE("spawnFlock recreates every tier in formation") {
  entt::registry registry;
  sim::FlockCounts counts{};
  counts[1] = 2;
  counts[3] = 1;

  sim::spawnFlock(registry, counts);

  REQUIRE(registry.view<sim::Sheep>().size() == 3u);
  std::vector<sim::Position> positions;
  bool foundTier3 = false;
  for (entt::entity e : registry.view<sim::Sheep, sim::Position>()) {
    const auto& sheep = registry.get<sim::Sheep>(e);
    const auto& pos = registry.get<sim::Position>(e);
    if (sheep.tier == 3) {
      foundTier3 = true;
      REQUIRE(sheep.grazeSpeed == Catch::Approx(4.0f));
    }
    for (const auto& other : positions) {
      REQUIRE((pos.x != other.x || pos.z != other.z));
    }
    positions.push_back(pos);
  }
  REQUIRE(foundTier3);
}

TEST_CASE("resetRun clears the flock inventory") {
  sim::World world;
  world.resetRun();

  for (const int count : world.flockByTier()) {
    REQUIRE(count == 0);
  }
}

TEST_CASE("inventory follows buys and merges") {
  sim::World world;
  world.startLevel(1);
  world.addMoney(50.0f);

  for (int i = 0; i < 10; ++i) {
    world.buySheep(1);
  }
  world.update(0.001f);

  REQUIRE(world.flockByTier()[1] == 0);
  REQUIRE(world.flockByTier()[2] == 1);
}
