#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <cstddef>
#include <string>
#include <vector>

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

TEST_CASE("simulation is paused outside Playing") {
  sim::World world;
  world.startLevel(1);
  world.addMoney(50.0f);
  world.buySheep(1);

  const auto sheep = *world.registry().view<sim::Sheep>().begin();
  auto& pos = world.registry().get<sim::Position>(sheep);
  pos = sim::Position{-9.0f, -9.0f};
  world.setCursor(-9.5f, -9.5f);

  const float grassBefore = world.pasture().totalRemaining();
  world.showTitle();
  world.update(1.0f);

  REQUIRE(pos.x == Catch::Approx(-9.0f));
  REQUIRE(pos.z == Catch::Approx(-9.0f));
  REQUIRE(world.pasture().totalRemaining() == Catch::Approx(grassBefore));
}

TEST_CASE("confirm walks Title -> LevelIntro -> Playing") {
  sim::World world;
  world.showTitle();

  world.confirm();
  REQUIRE(world.state() == sim::GameState::LevelIntro);
  REQUIRE(world.introTimer() == Catch::Approx(sim::kLevelIntroSeconds));

  world.update(0.5f);
  REQUIRE(world.state() == sim::GameState::LevelIntro);
  REQUIRE(world.introTimer() ==
          Catch::Approx(sim::kLevelIntroSeconds - 0.5f));

  world.confirm();
  REQUIRE(world.state() == sim::GameState::Playing);

  const float introTimer = world.introTimer();
  const int level = world.level();
  const float money = world.money();
  world.confirm();
  REQUIRE(world.state() == sim::GameState::Playing);
  REQUIRE(world.introTimer() == Catch::Approx(introTimer));
  REQUIRE(world.level() == level);
  REQUIRE(world.money() == Catch::Approx(money));
}

TEST_CASE("losing every sheep ends the game") {
  SECTION("losing the flock after it existed triggers GameOver") {
    sim::World world;
    world.startLevel(1);
    world.addMoney(50.0f);
    world.buySheep(1);
    world.update(0.1f);
    REQUIRE(world.hadSheepThisLevel());

    std::vector<entt::entity> sheep;
    for (entt::entity e : world.registry().view<sim::Sheep>()) {
      sheep.push_back(e);
    }
    for (entt::entity e : sheep) {
      world.registry().destroy(e);
    }

    world.update(0.1f);
    REQUIRE(world.state() == sim::GameState::GameOver);

    world.confirm();
    REQUIRE(world.state() == sim::GameState::TitleScreen);
  }

  SECTION("a fresh world with no sheep stays Playing") {
    sim::World world;
    REQUIRE(world.sheepCount() == 0);

    world.update(0.1f);
    REQUIRE(world.state() == sim::GameState::Playing);
    REQUIRE_FALSE(world.hadSheepThisLevel());
  }
}

TEST_CASE("tryBuySheep only works while Playing and affordable") {
  SECTION("purchases are rejected outside Playing") {
    sim::World world;
    world.showTitle();
    REQUIRE_FALSE(world.tryBuySheep());

    world.confirm();
    REQUIRE(world.state() == sim::GameState::LevelIntro);
    REQUIRE_FALSE(world.tryBuySheep());
    REQUIRE(world.sheepCount() == 0);

    world.confirm();
    REQUIRE(world.state() == sim::GameState::Playing);
    world.addMoney(50.0f);
    REQUIRE(world.tryBuySheep());
    REQUIRE(world.sheepCount() == 1);
  }

  SECTION("purchases are rejected when unaffordable") {
    sim::World world;
    world.addMoney(50.0f);
    const int affordableSheep = static_cast<int>(world.money() / 5.0f);
    for (int i = 0; i < affordableSheep; ++i) {
      REQUIRE(world.tryBuySheep());
    }
    REQUIRE_FALSE(world.canBuySheep());
    REQUIRE_FALSE(world.tryBuySheep());
    REQUIRE(world.sheepCount() == static_cast<std::size_t>(affordableSheep));
  }
}

TEST_CASE("devJumpToLevel(3) starts level 3 with a wolf and one sheep") {
  sim::World world;
  world.devJumpToLevel(3);

  REQUIRE(world.level() == 3);
  REQUIRE(world.state() == sim::GameState::Playing);
  REQUIRE(world.wolfCount() == 1);
  REQUIRE(world.sheepCount() == 1);
  REQUIRE(world.sheepCountOfTier(1) == 1);
}
