#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <string>

#include "sim/game_state.hpp"
#include "sim/world.hpp"

TEST_CASE("confirm advances the game state machine") {
  REQUIRE(sim::nextStateOnConfirm(sim::GameState::TitleScreen) ==
          sim::GameState::LevelIntro);
  REQUIRE(sim::nextStateOnConfirm(sim::GameState::LevelIntro) ==
          sim::GameState::Playing);
  REQUIRE(sim::nextStateOnConfirm(sim::GameState::Playing) ==
          sim::GameState::Playing);
  REQUIRE(sim::nextStateOnConfirm(sim::GameState::LevelComplete) ==
          sim::GameState::LevelIntro);
  REQUIRE(sim::nextStateOnConfirm(sim::GameState::GameOver) ==
          sim::GameState::TitleScreen);

  REQUIRE(std::string(sim::gameStateName(sim::GameState::Playing)) == "Playing");
}

TEST_CASE("world defaults to Playing and can show the title") {
  sim::World world;
  REQUIRE(world.state() == sim::GameState::Playing);
  REQUIRE(world.introTimer() == Catch::Approx(0.0f));
  REQUIRE(world.hadSheepThisLevel() == false);

  world.showTitle();
  REQUIRE(world.state() == sim::GameState::TitleScreen);
}
