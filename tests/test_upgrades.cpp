#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/upgrades.hpp"
#include "sim/wolf_ai.hpp"
#include "sim/world.hpp"

TEST_CASE("upgrade costs scale exponentially and deduct money") {
  sim::UpgradeState upgrades;
  float money = 1000.0f;

  REQUIRE(sim::upgradeLevel(upgrades, sim::UpgradeId::WhistleRadius) == 0);
  REQUIRE(sim::upgradeCost(upgrades, sim::UpgradeId::WhistleRadius) == 15);

  REQUIRE(sim::purchaseUpgrade(upgrades, sim::UpgradeId::WhistleRadius, money));
  REQUIRE(money == Catch::Approx(985.0f));
  REQUIRE(sim::upgradeLevel(upgrades, sim::UpgradeId::WhistleRadius) == 1);
  REQUIRE(sim::upgradeCost(upgrades, sim::UpgradeId::WhistleRadius) == 30);
  REQUIRE(sim::whistleRadiusBonus(upgrades) == Catch::Approx(0.75f));

  REQUIRE(sim::purchaseUpgrade(upgrades, sim::UpgradeId::WhistleRadius, money));
  REQUIRE(money == Catch::Approx(955.0f));
  REQUIRE(sim::upgradeLevel(upgrades, sim::UpgradeId::WhistleRadius) == 2);
  REQUIRE(sim::upgradeCost(upgrades, sim::UpgradeId::WhistleRadius) == 60);
  REQUIRE(sim::whistleRadiusBonus(upgrades) == Catch::Approx(1.5f));

  REQUIRE(sim::purchaseUpgrade(upgrades, sim::UpgradeId::PastureYield, money));
  REQUIRE(money == Catch::Approx(940.0f));
  REQUIRE(sim::upgradeLevel(upgrades, sim::UpgradeId::PastureYield) == 1);
  REQUIRE(sim::yieldMultiplier(upgrades) == Catch::Approx(1.25f));

  REQUIRE(sim::purchaseUpgrade(upgrades, sim::UpgradeId::Sheepdog, money));
  REQUIRE(money == Catch::Approx(925.0f));
  REQUIRE(sim::upgradeLevel(upgrades, sim::UpgradeId::Sheepdog) == 1);

  money = 0.0f;
  REQUIRE_FALSE(sim::purchaseUpgrade(upgrades, sim::UpgradeId::PastureYield, money));
  REQUIRE(money == Catch::Approx(0.0f));
  REQUIRE(sim::upgradeLevel(upgrades, sim::UpgradeId::PastureYield) == 1);
  REQUIRE_FALSE(sim::purchaseUpgrade(upgrades, sim::UpgradeId::Count, money));
}

TEST_CASE("PastureYield upgrade increases grass eaten per second") {
  sim::World baseline;
  sim::World upgraded;
  baseline.addMoney(100.0f);
  upgraded.addMoney(100.0f);
  baseline.buySheep(1);
  upgraded.buySheep(1);

  sim::UiCommand buyYield;
  buyYield.type = sim::UiCommand::Type::BuyUpgrade;
  buyYield.intValue = static_cast<int>(sim::UpgradeId::PastureYield);
  upgraded.dispatch(buyYield);
  REQUIRE(upgraded.snapshot().upgrades.yieldLevel == 1);

  const float baselineBefore = baseline.pasture().totalUnits();
  const float upgradedBefore = upgraded.pasture().totalUnits();
  baseline.update(0.25f);
  upgraded.update(0.25f);
  const float baselineEaten = baselineBefore - baseline.pasture().totalUnits();
  const float upgradedEaten = upgradedBefore - upgraded.pasture().totalUnits();

  REQUIRE(baselineEaten == Catch::Approx(0.25f));
  REQUIRE(upgradedEaten > baselineEaten);
  REQUIRE(upgradedEaten == Catch::Approx(baselineEaten * 1.25f));
}

TEST_CASE("Sheepdog upgrade spawns dogs on level start") {
  sim::World world;
  world.addMoney(5.0f);

  sim::UiCommand buySheepdog;
  buySheepdog.type = sim::UiCommand::Type::BuyUpgrade;
  buySheepdog.intValue = static_cast<int>(sim::UpgradeId::Sheepdog);
  world.dispatch(buySheepdog);

  REQUIRE(world.snapshot().upgrades.sheepdogLevel == 1);
  REQUIRE(world.registry().view<sim::Sheepdog>().size() == 0);

  world.startLevel(1);

  REQUIRE(world.registry().view<sim::Sheepdog>().size() == 1);
}
