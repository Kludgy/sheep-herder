#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/boids.hpp"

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

  REQUIRE(reg.get<sim::Velocity>(sheep).x == Catch::Approx(-3.0f));
}

TEST_CASE("applyFlock integrates a lone sheep") {
  entt::registry reg;

  const auto sheep = reg.create();
  reg.emplace<sim::Sheep>(sheep);
  reg.emplace<sim::Position>(sheep);
  reg.emplace<sim::Velocity>(sheep, sim::Velocity{1.0f, 0.0f});

  sim::applyFlock(reg, 0.5f);

  REQUIRE(reg.get<sim::Position>(sheep).x == Catch::Approx(0.5f));
}
