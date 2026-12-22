#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/steering.hpp"
#include "sim/tuning.hpp"

TEST_CASE("fleeDamping fades grass seeking near the cursor") {
  const sim::Position sheep{0.0f, 0.0f};

  REQUIRE(sim::fleeDamping(sheep, sim::Position{0.0f, 0.0f}) == 0.0f);
  REQUIRE(sim::fleeDamping(sheep, sim::Position{2.5f, 0.0f}) == Catch::Approx(0.5f));
  REQUIRE(sim::fleeDamping(sheep, sim::Position{20.0f, 0.0f}) == Catch::Approx(1.0f));
}

TEST_CASE("grassSeekDirection points to the nearest grassy tile") {
  sim::Pasture pasture;
  pasture.clear();
  pasture.setTileAmount(8, 8, 1.0f);

  SECTION("points toward and normalizes the direction to the nearest tile") {
    const sim::Velocity dir = sim::grassSeekDirection(pasture, sim::Position{0.0f, 0.0f});

    REQUIRE(dir.x > 0.0f);
    REQUIRE(dir.z > 0.0f);
    REQUIRE(std::sqrt(dir.x * dir.x + dir.z * dir.z) == Catch::Approx(1.0f));
  }

  SECTION("returns zero when no grass remains") {
    pasture.clear();

    const sim::Velocity dir = sim::grassSeekDirection(pasture, sim::Position{0.0f, 0.0f});

    REQUIRE(dir.x == Catch::Approx(0.0f));
    REQUIRE(dir.z == Catch::Approx(0.0f));
  }

  SECTION("returns zero within the arrival radius of a full tile") {
    const sim::Position center = sim::tileCenter(8, 8);
    const sim::Position from{center.x + 0.1f, center.z};

    const sim::Velocity dir = sim::grassSeekDirection(pasture, from);

    REQUIRE(dir.x == Catch::Approx(0.0f));
    REQUIRE(dir.z == Catch::Approx(0.0f));
  }
}

TEST_CASE("applyGrassSeek accelerates sheep toward grass and not when cursor is on top") {
  entt::registry registry;
  const auto sheep = registry.create();
  registry.emplace<sim::Sheep>(sheep);
  registry.emplace<sim::Position>(sheep, sim::Position{0.0f, 0.0f});
  registry.emplace<sim::Velocity>(sheep);

  sim::Pasture pasture;
  pasture.clear();
  pasture.setTileAmount(8, 8, 1.0f);

  SECTION("accelerates toward grass when the cursor is far away") {
    sim::applyGrassSeek(registry, pasture, sim::Position{100.0f, 100.0f}, 0.1f);

    const auto& vel = registry.get<sim::Velocity>(sheep);
    REQUIRE(vel.x > 0.0f);
    REQUIRE(vel.z > 0.0f);
  }

  SECTION("does not accelerate when the cursor is on top of the sheep") {
    sim::applyGrassSeek(registry, pasture, sim::Position{0.0f, 0.0f}, 0.1f);

    const auto& vel = registry.get<sim::Velocity>(sheep);
    REQUIRE(vel.x == Catch::Approx(0.0f));
    REQUIRE(vel.z == Catch::Approx(0.0f));
  }
}
