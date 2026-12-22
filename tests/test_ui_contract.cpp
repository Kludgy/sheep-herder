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

TEST_CASE("dispatch drives the world headlessly") {
  sim::World world;
  world.showTitle();

  const sim::UiCommand confirm{sim::UiCommand::Type::Confirm};
  world.dispatch(confirm);
  world.dispatch(confirm);
  REQUIRE(world.state() == sim::GameState::Playing);

  world.dispatch(sim::UiCommand{sim::UiCommand::Type::BuySheep});
  REQUIRE(world.sheepCount() == 1u);

  world.dispatch(
      sim::UiCommand{sim::UiCommand::Type::SetPointerWorld, 2.0f, 3.0f});
  REQUIRE(world.cursorPosition().x == Catch::Approx(2.0f));
  REQUIRE(world.cursorPosition().z == Catch::Approx(3.0f));

  world.dispatch(sim::UiCommand{sim::UiCommand::Type::DevJumpLevel, 0.0f, 0.0f,
                                0.0f, 3});
  REQUIRE(world.level() == 3);
}

TEST_CASE("snapshot reports the last payout") {
  sim::World world;
  world.resetRun();
  world.clearGrass();
  world.update(0.1f);

  REQUIRE(world.snapshot().lastPayout == Catch::Approx(10.0f));
}

TEST_CASE("snapshot exposes active tuning values") {
  sim::World world;
  world.dispatch(sim::UiCommand{
      sim::UiCommand::Type::SetTuning, 0.0f, 0.0f, 5.0f,
      static_cast<int>(sim::TuningKey::WolfCooldown)});

  REQUIRE(world.snapshot().tuning.wolfCooldown == Catch::Approx(5.0f));
}

TEST_CASE("snapshot preserves gameplay sound events for explicit drain") {
  sim::World world;
  world.resetRun();
  world.buySheep(1);

  const sim::UiSnapshot snapshot = world.snapshot();
  REQUIRE(snapshot.events.empty());

  const auto events = world.drainSoundEvents();
  REQUIRE(events.size() == 1u);
  REQUIRE(events[0].id == sim::SoundId::BuySheep);
  REQUIRE(events[0].tier == 1);

  REQUIRE(world.drainSoundEvents().empty());
}
