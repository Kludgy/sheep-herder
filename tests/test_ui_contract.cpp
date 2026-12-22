#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/ui_contract.hpp"
#include "sim/world.hpp"

TEST_CASE("ui contract defaults are inert") {
  const sim::UiCommand command;
  REQUIRE(command.type == sim::UiCommand::Type::Confirm);

  const sim::UiSnapshot snapshot;
  REQUIRE(snapshot.level == 1);
  for (int tier = 0; tier <= sim::kMaxSheepTier; ++tier) {
    REQUIRE(snapshot.tierCounts[tier] == 0);
  }
}

TEST_CASE("snapshot mirrors world state") {
  sim::World world;
  world.resetRun();
  world.buySheep(1);

  const sim::UiSnapshot snapshot = world.snapshot();
  REQUIRE(snapshot.money == Catch::Approx(world.money()));
  REQUIRE(snapshot.level == 1);
  REQUIRE(snapshot.sheepCount == 1);
  REQUIRE(snapshot.tierCounts[1] == 1);
  REQUIRE(snapshot.grassCapacity == Catch::Approx(100.0f));
}
