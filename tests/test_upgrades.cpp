#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "sim/upgrades.hpp"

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
