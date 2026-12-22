#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include "sim/boids.hpp"
#include "sim/tuning.hpp"
#include "sim/world.hpp"

TEST_CASE("TuningConfig defaults match playtested values") {
  const sim::TuningConfig tuning;

  REQUIRE(tuning.fleeWeight == Catch::Approx(0.276f));
  REQUIRE(tuning.wolfCooldown == Catch::Approx(2.0f));
  REQUIRE(tuning.grassSeekWeight == Catch::Approx(1.165f));
}

TEST_CASE("setTuning updates and clamps fields") {
  sim::TuningConfig tuning;

  sim::setTuning(tuning, sim::TuningKey::FleeWeight, 7.0f);
  REQUIRE(tuning.fleeWeight == Catch::Approx(7.0f));

  sim::setTuning(tuning, sim::TuningKey::MergeThreshold, 0.0f);
  REQUIRE(tuning.mergeThreshold == Catch::Approx(2.0f));
}

TEST_CASE("SetTuning command changes starting money") {
  sim::World world;
  sim::UiCommand command;
  command.type = sim::UiCommand::Type::SetTuning;
  command.intValue = static_cast<int>(sim::TuningKey::StartingMoney);
  command.value = 99.0f;

  world.dispatch(command);
  world.resetRun();

  REQUIRE(world.money() == Catch::Approx(99.0f));
}

TEST_CASE("flee weight is tunable") {
  entt::registry registry;
  sim::TuningConfig tuning;
  tuning.fleeWeight = 6.0f;
  registry.ctx().emplace<sim::TuningConfig>(tuning);

  const entt::entity sheep = registry.create();
  registry.emplace<sim::Sheep>(sheep);
  registry.emplace<sim::Position>(sheep, sim::Position{0.0f, 0.0f});
  registry.emplace<sim::Velocity>(sheep);

  const entt::entity player = registry.create();
  registry.emplace<sim::Player>(player);
  registry.emplace<sim::Position>(player, sim::Position{1.0f, 0.0f});

  sim::applyFlee(registry);

  REQUIRE(registry.get<sim::Velocity>(sheep).x == Catch::Approx(-6.0f));
}

TEST_CASE("merge threshold is tunable") {
  sim::World world;
  sim::UiCommand command;
  command.type = sim::UiCommand::Type::SetTuning;
  command.intValue = static_cast<int>(sim::TuningKey::MergeThreshold);
  command.value = 2.0f;

  world.dispatch(command);
  world.resetRun();
  world.addMoney(10.0f);
  world.buySheep(1);
  world.buySheep(1);
  world.update(0.001f);

  REQUIRE(world.sheepCountOfTier(2) == 1);
}

TEST_CASE("zero grass seek weight stops seeking") {
  entt::registry registry;
  sim::TuningConfig tuning;
  tuning.grassSeekWeight = 0.0f;
  registry.ctx().emplace<sim::TuningConfig>(tuning);

  const entt::entity sheep = registry.create();
  registry.emplace<sim::Sheep>(sheep);
  registry.emplace<sim::Position>(sheep, sim::Position{0.0f, 0.0f});
  registry.emplace<sim::Velocity>(sheep);

  const sim::Pasture pasture;
  sim::applyGrassSeek(registry, pasture, sim::Position{100.0f, 100.0f}, 1.0f);

  const auto& velocity = registry.get<sim::Velocity>(sheep);
  REQUIRE(velocity.x == Catch::Approx(0.0f));
  REQUIRE(velocity.z == Catch::Approx(0.0f));
}

TEST_CASE("wolf speed scale is tunable") {
  entt::registry reg;
  sim::TuningConfig tuning;
  tuning.wolfSpeedScale = 2.0f;
  reg.ctx().emplace<sim::TuningConfig>(tuning);

  const entt::entity wolf = reg.create();
  reg.emplace<sim::Wolf>(wolf);
  reg.emplace<sim::Position>(wolf, sim::Position{0.0f, 0.0f});

  const entt::entity sheep = reg.create();
  reg.emplace<sim::Sheep>(sheep);
  reg.emplace<sim::Position>(sheep, sim::Position{10.0f, 0.0f});

  sim::chaseNearestSheep(reg, 1.0f);

  REQUIRE(reg.get<sim::Position>(wolf).x == Catch::Approx(6.0f));
}
