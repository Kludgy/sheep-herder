#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/boids.hpp"
#include "sim/world.hpp"

TEST_CASE("applyFlee pushes sheep away from the player") {
  entt::registry reg;

  const auto sheep = reg.create();
  reg.emplace<sim::Sheep>(sheep);
  reg.emplace<sim::Position>(sheep, sim::Position{0.0f, 0.0f});
  reg.emplace<sim::Velocity>(sheep);

  const auto player = reg.create();
  reg.emplace<sim::Player>(player);
  reg.emplace<sim::Position>(player, sim::Position{1.0f, 0.0f});

  sim::applyFlee(reg);

  REQUIRE(reg.get<sim::Velocity>(sheep).x ==
          Catch::Approx(-sim::TuningConfig{}.fleeWeight));
}

TEST_CASE("applyFlock integrates a lone sheep") {
  entt::registry reg;

  const auto sheep = reg.create();
  reg.emplace<sim::Sheep>(sheep);
  reg.emplace<sim::Position>(sheep);
  reg.emplace<sim::Velocity>(sheep, sim::Velocity{1.0f, 0.0f});

  SECTION("applies the configured velocity damping") {
    sim::applyFlock(reg, 0.5f);

    REQUIRE(reg.get<sim::Position>(sheep).x ==
            Catch::Approx(std::pow(sim::TuningConfig{}.velocityDamping, 30.0f) * 0.5f));
  }

  SECTION("integrates without deceleration when velocity damping is one") {
    sim::TuningConfig tuning{};
    tuning.velocityDamping = 1.0f;
    reg.ctx().insert_or_assign(tuning);

    sim::applyFlock(reg, 0.5f);

    REQUIRE(reg.get<sim::Position>(sheep).x == Catch::Approx(0.5f));
  }
}

TEST_CASE("world update still flees sheep from the cursor") {
  sim::World world;
  world.buySheep(1);
  world.setCursor(1.0f, 0.0f);

  world.update(0.1f);

  float sheepX = 0.0f;
  for (const auto [entity, sheep, position] :
       world.registry().view<sim::Sheep, sim::Position>().each()) {
    (void)entity;
    (void)sheep;
    sheepX = position.x;
  }

  REQUIRE(world.sheepCount() == 1);
  REQUIRE(sheepX < 0.0f);
}
