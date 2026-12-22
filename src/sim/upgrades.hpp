#pragma once

#include <algorithm>
#include <cmath>

namespace sim {

enum class UpgradeId : int {
  WhistleRadius = 0,
  PastureYield = 1,
  Sheepdog = 2,
  Count = 3
};

struct UpgradeState {
  int whistleLevel{0};
  int yieldLevel{0};
  int sheepdogLevel{0};
};

inline int upgradeLevel(const UpgradeState& u, UpgradeId id) {
  switch (id) {
    case UpgradeId::WhistleRadius:
      return u.whistleLevel;
    case UpgradeId::PastureYield:
      return u.yieldLevel;
    case UpgradeId::Sheepdog:
      return u.sheepdogLevel;
    case UpgradeId::Count:
      return 0;
  }
  return 0;
}

inline int upgradeCost(const UpgradeState& u, UpgradeId id) {
  const int lvl = upgradeLevel(u, id);
  return 15 * (1 << lvl);
}

inline float whistleRadiusBonus(const UpgradeState& u) {
  return 0.75f * static_cast<float>(u.whistleLevel);
}

inline float yieldMultiplier(const UpgradeState& u) {
  return 1.0f + 0.25f * static_cast<float>(u.yieldLevel);
}

inline bool purchaseUpgrade(UpgradeState& u, UpgradeId id, float& money) {
  int* level = nullptr;
  switch (id) {
    case UpgradeId::WhistleRadius:
      level = &u.whistleLevel;
      break;
    case UpgradeId::PastureYield:
      level = &u.yieldLevel;
      break;
    case UpgradeId::Sheepdog:
      level = &u.sheepdogLevel;
      break;
    case UpgradeId::Count:
      return false;
  }

  const int cost = upgradeCost(u, id);
  if (money < static_cast<float>(cost)) return false;

  money -= static_cast<float>(cost);
  ++(*level);
  return true;
}

}  // namespace sim
