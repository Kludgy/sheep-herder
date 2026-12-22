#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include "sim/arena.hpp"
#include "sim/world.hpp"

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

TEST_CASE("clampActorsToArena clamps sheep and wolves and stops outward velocity") {
  entt::registry reg;

  const auto sheep = reg.create();
  reg.emplace<sim::Sheep>(sheep);
  reg.emplace<sim::Position>(sheep, sim::Position{14.0f, 0.0f});
  reg.emplace<sim::Velocity>(sheep, sim::Velocity{2.0f, 1.0f});

  const auto wolf = reg.create();
  reg.emplace<sim::Wolf>(wolf);
  reg.emplace<sim::Position>(wolf, sim::Position{-30.0f, 30.0f});

  // A sheep with no Velocity component must not crash the clamp.
  const auto bareSheep = reg.create();
  reg.emplace<sim::Sheep>(bareSheep);
  reg.emplace<sim::Position>(bareSheep, sim::Position{0.0f, -11.0f});

  sim::clampActorsToArena(reg);

  const auto& sheepPos = reg.get<sim::Position>(sheep);
  REQUIRE(sheepPos.x == Catch::Approx(10.0f));
  REQUIRE(sheepPos.z == Catch::Approx(0.0f));
  const auto& sheepVel = reg.get<sim::Velocity>(sheep);
  REQUIRE(sheepVel.x == Catch::Approx(0.0f));
  REQUIRE(sheepVel.z == Catch::Approx(1.0f));

  const auto& wolfPos = reg.get<sim::Position>(wolf);
  REQUIRE(wolfPos.x == Catch::Approx(-10.0f));
  REQUIRE(wolfPos.z == Catch::Approx(10.0f));

  const auto& barePos = reg.get<sim::Position>(bareSheep);
  REQUIRE(barePos.x == Catch::Approx(0.0f));
  REQUIRE(barePos.z == Catch::Approx(-10.0f));
}

TEST_CASE("world update keeps sheep inside the arena") {
  sim::World world;
  // A fresh World has no money, so fund the purchase explicitly.
  world.addMoney(5.0f);
  world.buySheep(1);
  REQUIRE(world.sheepCount() == 1);

  // Teleport the only sheep far outside the playable field.
  for (auto [e, sheep, pos] : world.registry().view<sim::Sheep, sim::Position>().each()) {
    (void)e;
    (void)sheep;
    pos.x = 50.0f;
    pos.z = -50.0f;
  }

  world.update(0.1f);

  for (const auto [e, sheep, pos] : world.registry().view<sim::Sheep, sim::Position>().each()) {
    (void)e;
    (void)sheep;
    REQUIRE(std::abs(pos.x) <= 10.0f);
    REQUIRE(std::abs(pos.z) <= 10.0f);
  }
}
