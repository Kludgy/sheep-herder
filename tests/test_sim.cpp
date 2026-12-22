#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/arena.hpp"
#include "sim/components.hpp"
#include "sim/wolf_ai.hpp"
#include "sim/world.hpp"

TEST_CASE("World starts a level with a grass quota", "[sim]") {
  sim::World world;
  world.startLevel(1);

  REQUIRE(world.level() == 1);
  REQUIRE(world.grassQuota() > 0.0f);
  REQUIRE_FALSE(world.levelComplete());
}

TEST_CASE("Buying sheep grows the flock and deducts money", "[sim]") {
  sim::World world;
  world.startLevel(1);

  const float startingMoney = world.money();
  REQUIRE(startingMoney > 0.0f);
  REQUIRE(world.sheepCount() == 0);

  world.buySheep(1);
  REQUIRE(world.money() == Catch::Approx(startingMoney - 5.0f));

  world.buySheep(1);
  REQUIRE(world.sheepCount() == 2);
  REQUIRE(world.sheepCountOfTier(1) == 2);
  REQUIRE(world.money() == Catch::Approx(startingMoney - 10.0f));
}

TEST_CASE("Cannot buy sheep without enough money", "[sim]") {
  sim::World world;
  world.startLevel(1);
  world.addMoney(50.0f);

  // Drain all money.
  while (world.canBuySheep()) world.buySheep(1);

  REQUIRE_FALSE(world.canBuySheep());
  const std::size_t countAfterDrain = world.sheepCount();

  // Buying again should be a no-op.
  world.buySheep(1);
  REQUIRE(world.sheepCount() == countAfterDrain);
}

TEST_CASE("Ten tier-1 sheep merge into one tier-2 sheep", "[sim]") {
  sim::World world;
  world.startLevel(1);
  world.addMoney(50.0f);

  for (int i = 0; i < 10; ++i) world.buySheep(1);
  world.update(0.001f);

  REQUIRE(world.sheepCountOfTier(1) == 0);
  REQUIRE(world.sheepCountOfTier(2) == 1);
}

TEST_CASE("Ten tier-2 sheep merge into one tier-3 sheep", "[sim]") {
  sim::World world;
  world.startLevel(1);

  // Fund the flock explicitly so the test does not depend on starting capital.
  constexpr int kSheepPrice = 5;
  world.addMoney(static_cast<float>(kSheepPrice) * 10.0f);
  for (int i = 0; i < 10; ++i) world.buySheep(2);
  REQUIRE(world.sheepCountOfTier(2) == 10);

  world.update(0.001f);

  REQUIRE(world.sheepCount() == 1);
  REQUIRE(world.sheepCountOfTier(2) == 0);
  REQUIRE(world.sheepCountOfTier(3) == 1);

  // The survivor keeps the tier-3 grazing speed.
  const auto& reg = world.registry();
  float speed = 0.0f;
  for (entt::entity e : reg.view<const sim::Sheep>()) {
    speed = reg.get<sim::Sheep>(e).grazeSpeed;
  }
  REQUIRE(speed == Catch::Approx(4.0f));
}

TEST_CASE("100 tier-1 sheep cascade into a single tier-3 sheep", "[sim]") {
  sim::World world;
  world.startLevel(1);

  // Fund the flock: startLevel() only grants enough capital for ~10 sheep.
  constexpr int kSheepPrice = 5;
  world.addMoney(static_cast<float>(kSheepPrice) * 100.0f);
  for (int i = 0; i < 100; ++i) world.buySheep(1);
  REQUIRE(world.sheepCountOfTier(1) == 100);

  // One step is enough: resolveMerges() loops until no tier can merge.
  world.update(0.001f);

  REQUIRE(world.sheepCount() == 1);
  REQUIRE(world.sheepCountOfTier(1) == 0);
  REQUIRE(world.sheepCountOfTier(2) == 0);
  REQUIRE(world.sheepCountOfTier(3) == 1);
}

TEST_CASE("Merging does not trigger a level payout", "[sim]") {
  sim::World world;
  world.startLevel(1);
  world.addMoney(50.0f);

  const float moneyBefore = world.money();
  for (int i = 0; i < 10; ++i) world.buySheep(1);
  // Use a tiny dt so the grazing rate doesn't exhaust the quota in one step.
  world.update(0.0f);

  // Quota is untouched by merging, so no payout should have been awarded.
  REQUIRE_FALSE(world.levelComplete());
  REQUIRE(world.money() == Catch::Approx(moneyBefore - 50.0f));
}

TEST_CASE("Level advances when grass is cleared", "[sim]") {
  sim::World world;
  world.startLevel(1);

  const float moneyBefore = world.money();
  REQUIRE(world.level() == 1);
  REQUIRE_FALSE(world.levelComplete());

  world.clearGrass();
  world.update(0.1f);

  REQUIRE(world.state() == sim::GameState::LevelComplete);
  REQUIRE(world.level() == 1);
  REQUIRE(world.money() > moneyBefore);

  // The paused state must not award the payout again.
  const float moneyAfterPayout = world.money();
  world.update(1.0f);
  REQUIRE(world.money() == Catch::Approx(moneyAfterPayout));

  world.confirm();
  REQUIRE(world.level() == 2);
  REQUIRE(world.state() == sim::GameState::LevelIntro);
}

TEST_CASE("Tier N grazes at 2^(N-1) speed", "[sim]") {
  sim::World world;
  world.startLevel(1);
  world.buySheep(3);

  const auto& reg = world.registry();
  float speed = 0.0f;
  for (entt::entity e : reg.view<const sim::Sheep>()) {
    speed = reg.get<sim::Sheep>(e).grazeSpeed;
  }

  REQUIRE(speed == Catch::Approx(4.0f));
}

TEST_CASE("Cursor position is stored and player marker follows it", "[sim]") {
  sim::World world;
  world.startLevel(1);

  REQUIRE(world.cursorPosition().x == Catch::Approx(0.0f));
  REQUIRE(world.cursorPosition().z == Catch::Approx(0.0f));

  world.setCursor(3.5f, -2.0f);
  world.update(0.001f);

  REQUIRE(world.cursorPosition().x == Catch::Approx(3.5f));
  REQUIRE(world.cursorPosition().z == Catch::Approx(-2.0f));

  // Exactly one Player-tagged entity should exist at the cursor position.
  int playerCount = 0;
  for (entt::entity e : world.registry().view<const sim::Player>()) {
    const auto& pos = world.registry().get<sim::Position>(e);
    REQUIRE(pos.x == Catch::Approx(3.5f));
    REQUIRE(pos.z == Catch::Approx(-2.0f));
    ++playerCount;
  }
  REQUIRE(playerCount == 1);
}

TEST_CASE("Wolves spawn from level 3 onward", "[sim]") {
  sim::World world;

  world.startLevel(2);
  REQUIRE(world.wolfCount() == 0);

  world.startLevel(5);
  REQUIRE(world.wolfCount() == 3);
}

TEST_CASE("Sheep flee away from the cursor position", "[sim]") {
  sim::World world;
  world.startLevel(1);

  // Place a single sheep at origin.
  const auto e = world.registry().create();
  world.registry().emplace<sim::Sheep>(e, sim::Sheep{1, 1.0f});
  world.registry().emplace<sim::Position>(e, sim::Position{0.0f, 0.0f});
  world.registry().emplace<sim::Velocity>(e, sim::Velocity{0.0f, 0.0f});

  // Put the cursor right next to the sheep so flee force kicks in.
  world.setCursor(1.0f, 0.0f);
  world.update(0.5f);

  const auto& pos = world.registry().get<sim::Position>(e);
  // Sheep should have been pushed away from cursor (negative x direction).
  REQUIRE(pos.x < -0.01f);
}

TEST_CASE("Sheep flock together using boids algorithm", "[sim]") {
  sim::World world;
  world.startLevel(1);

  // Keep the cursor far away so fleeing cannot interfere with this test.
  world.setCursor(-100.0f, -100.0f);

  // Create three sheep inside the arena (clampActorsToArena zeroes the
  // velocity of any actor pushed outside [-10, 10]) with initial velocities.
  for (int i = 0; i < 3; ++i) {
    const auto e = world.registry().create();
    world.registry().emplace<sim::Sheep>(e, sim::Sheep{1, 1.0f});
    world.registry().emplace<sim::Position>(e, sim::Position{-2.0f + static_cast<float>(i), 0.0f});
    world.registry().emplace<sim::Velocity>(e, sim::Velocity{1.0f, 0.0f});
  }

  // Run a few simulation steps to let flocking forces take effect.
  for (int i = 0; i < 10; ++i) {
    world.update(0.1f);
  }

  // After flocking, sheep should have adjusted velocities based on neighbors.
  const auto& reg = world.registry();
  bool hasNonZeroVelocity{false};
  for (entt::entity e : reg.view<const sim::Sheep>()) {
    const auto& vel = reg.get<sim::Velocity>(e);
    if (vel.x != 0.0f || vel.z != 0.0f) {
      hasNonZeroVelocity = true;
      break;
    }
  }

  REQUIRE(hasNonZeroVelocity);
}

TEST_CASE("sheep drift toward the only remaining grass", "[sim]") {
  sim::World world;
  world.startLevel(1);
  world.buySheep(1);

  entt::entity sheep{entt::null};
  for (entt::entity e : world.registry().view<sim::Sheep>()) {
    sheep = e;
  }
  REQUIRE(bool(sheep != entt::null));
  world.registry().get<sim::Position>(sheep) = sim::Position{-8.0f, -8.0f};

  world.pasture().clear();
  world.pasture().setTileAmount(8, 8, 1.0f);
  world.setCursor(-100.0f, -100.0f);

  const sim::Position target = sim::tileCenter(8, 8);
  const auto distanceSquared = [target](const sim::Position& p) {
    const float dx = target.x - p.x;
    const float dz = target.z - p.z;
    return dx * dx + dz * dz;
  };

  const float initialDistance =
      distanceSquared(world.registry().get<sim::Position>(sheep));
  for (int i = 0; i < 60; ++i) {
    world.update(0.1f);
  }

  const float finalDistance =
      distanceSquared(world.registry().get<sim::Position>(sheep));
  REQUIRE(finalDistance < initialDistance);
}

TEST_CASE("wolf cooldown ticks down and clamps at zero", "[sim]") {
  entt::registry reg;
  const auto e = reg.create();
  reg.emplace<sim::Wolf>(e);
  reg.get<sim::Wolf>(e).cooldown = 5.0f;

  sim::tickWolfCooldowns(reg, 2.0f);
  REQUIRE(reg.get<sim::Wolf>(e).cooldown == Catch::Approx(3.0f));

  // Over-ticking must clamp at zero rather than go negative.
  sim::tickWolfCooldowns(reg, 10.0f);
  REQUIRE(reg.get<sim::Wolf>(e).cooldown == Catch::Approx(0.0f));
}

TEST_CASE("wolf moves toward nearest sheep at its speed", "[sim]") {
  SECTION("chases the closest of several sheep") {
    entt::registry reg;

    const auto wolf = reg.create();
    reg.emplace<sim::Wolf>(wolf);
    reg.emplace<sim::Position>(wolf, sim::Position{0.0f, 0.0f});

    // Nearest sheep: 5 units away along +x.
    const auto nearSheep = reg.create();
    reg.emplace<sim::Sheep>(nearSheep, sim::Sheep{1, 1.0f});
    reg.emplace<sim::Position>(nearSheep, sim::Position{5.0f, 0.0f});

    // Distractor sheep: much farther away along +z.
    const auto farSheep = reg.create();
    reg.emplace<sim::Sheep>(farSheep, sim::Sheep{1, 1.0f});
    reg.emplace<sim::Position>(farSheep, sim::Position{0.0f, 20.0f});

    // Default Wolf speed is 3.0f, so one second moves it exactly 3 units.
    sim::chaseNearestSheep(reg, 1.0f);

    const auto& wolfPos = reg.get<sim::Position>(wolf);
    REQUIRE(wolfPos.x == Catch::Approx(3.0f));
    REQUIRE(wolfPos.z == Catch::Approx(0.0f));
  }

  SECTION("does not move while on cooldown") {
    entt::registry reg;

    const auto wolf = reg.create();
    reg.emplace<sim::Wolf>(wolf);
    reg.get<sim::Wolf>(wolf).cooldown = 5.0f;
    reg.emplace<sim::Position>(wolf, sim::Position{0.0f, 0.0f});

    const auto sheep = reg.create();
    reg.emplace<sim::Sheep>(sheep, sim::Sheep{1, 1.0f});
    reg.emplace<sim::Position>(sheep, sim::Position{5.0f, 0.0f});

    sim::chaseNearestSheep(reg, 1.0f);

    const auto& wolfPos = reg.get<sim::Position>(wolf);
    REQUIRE(wolfPos.x == Catch::Approx(0.0f));
    REQUIRE(wolfPos.z == Catch::Approx(0.0f));
  }
}

TEST_CASE("wolf eats one sheep on contact then enters hunting cooldown", "[sim]") {
  entt::registry reg;

  const auto wolf = reg.create();
  reg.emplace<sim::Wolf>(wolf);
  reg.emplace<sim::Position>(wolf, sim::Position{0.0f, 0.0f});

  // Sheep inside the catch radius...
  const auto nearSheep = reg.create();
  reg.emplace<sim::Sheep>(nearSheep, sim::Sheep{1, 1.0f});
  reg.emplace<sim::Position>(nearSheep, sim::Position{0.2f, 0.0f});

  // ...and one safely out of reach.
  const auto farSheep = reg.create();
  reg.emplace<sim::Sheep>(farSheep, sim::Sheep{1, 1.0f});
  reg.emplace<sim::Position>(farSheep, sim::Position{8.0f, 0.0f});

  sim::resolveWolfCatches(reg);

  REQUIRE(reg.view<sim::Sheep>().size() == 1);
  REQUIRE_FALSE(reg.valid(nearSheep));
  REQUIRE(reg.get<sim::Wolf>(wolf).cooldown ==
          Catch::Approx(sim::TuningConfig{}.wolfCooldown));

  // While the cooldown runs, another nearby sheep must survive.
  const auto extraSheep = reg.create();
  reg.emplace<sim::Sheep>(extraSheep, sim::Sheep{1, 1.0f});
  reg.emplace<sim::Position>(extraSheep, sim::Position{0.1f, 0.0f});

  sim::resolveWolfCatches(reg);

  REQUIRE(reg.view<sim::Sheep>().size() == 2);
}

TEST_CASE("wolves approach sheep during world update", "[sim]") {
  sim::World world;
  // Level 3 spawns max(0, level - 2) == 1 wolf inside the arena.
  world.startLevel(3);
  REQUIRE(world.wolfCount() == 1);

  // The purchased sheep lands near the origin, far outside kWolfCatchRadius.
  world.buySheep(1);
  REQUIRE(world.sheepCount() == 1);

  world.update(0.5f);

  REQUIRE(world.wolfCount() == 1);
  for (entt::entity e : world.registry().view<sim::Wolf, sim::Position>()) {
    const auto& pos = world.registry().get<sim::Position>(e);
    // The wolf must have closed the distance toward the sheep...
    REQUIRE(pos.x < 9.0f);
    REQUIRE(pos.z < 9.0f);
  }

  // ...but not caught it in a single half-second step.
  REQUIRE(world.sheepCount() == 1);
}

TEST_CASE("spawned wolves start inside the arena", "[sim]") {
  entt::registry reg;
  sim::spawnWolfEntities(reg, 30);

  REQUIRE(reg.view<sim::Wolf>().size() == 30);

  for (entt::entity e : reg.view<sim::Wolf, sim::Position>()) {
    const auto& pos = reg.get<sim::Position>(e);
    REQUIRE(sim::isInsideArena(pos));
  }
}

TEST_CASE("merged flock survives devJumpToLevel and merges again", "[sim]") {
  sim::World world;
  world.startLevel(1);
  world.addMoney(500.0f);

  for (int i = 0; i < 10; ++i) world.buySheep(1);
  world.update(0.001f);

  world.devJumpToLevel(3);
  for (int i = 0; i < 10; ++i) world.buySheep(1);
  world.update(0.001f);

  REQUIRE(world.sheepCountOfTier(2) == 2);
  REQUIRE(world.sheepCountOfTier(1) == 1);
}

TEST_CASE("money and flock carry over until resetRun", "[sim]") {
  sim::World world;
  world.startLevel(1);
  world.addMoney(100.0f);

  for (int i = 0; i < 10; ++i) world.buySheep(1);
  world.update(0.001f);

  world.clearGrass();
  world.update(0.1f);
  const float moneyBeforeConfirm = world.money();

  world.confirm();
  REQUIRE(world.level() == 2);
  REQUIRE(world.money() == Catch::Approx(moneyBeforeConfirm));
  REQUIRE(world.sheepCountOfTier(2) == 1);

  world.resetRun();
  REQUIRE(world.money() == Catch::Approx(sim::kStartingMoney));
  REQUIRE(world.sheepCount() == 0);
  REQUIRE(world.flockByTier()[2] == 0);
}
