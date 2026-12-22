#pragma once

#include <algorithm>

#include <entt/entt.hpp>

#include "sim/components.hpp"

namespace sim {

struct FlockLedger {
  FlockCounts* counts{nullptr};
};

inline float grazeSpeedForTier(int tier) {
  return static_cast<float>(1u << (std::clamp(tier, 1, kMaxSheepTier) - 1));
}

inline entt::entity spawnSheepEntity(entt::registry& registry, int tier,
                                     const Position& pos) {
  const auto e = registry.create();
  registry.emplace<Sheep>(e, Sheep{tier, grazeSpeedForTier(tier)});
  registry.emplace<Position>(e, Position{pos});
  registry.emplace<Velocity>(e, Velocity{});
  return e;
}

inline void spawnFlock(entt::registry& registry, const FlockCounts& counts) {
  int n = 0;
  for (int tier = 1; tier <= kMaxSheepTier; ++tier) {
    for (int i = 0; i < counts[tier]; ++i) {
      spawnSheepEntity(
          registry, tier,
          Position{-4.5f + static_cast<float>(n % 10),
                   -4.5f + static_cast<float>((n / 10) % 10)});
      ++n;
    }
  }
}

}  // namespace sim
