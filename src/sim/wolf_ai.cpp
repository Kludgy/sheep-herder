#include "sim/wolf_ai.hpp"

#include <algorithm>

namespace sim {

void spawnWolfEntities(entt::registry& registry, int count) {
  for (int i = 0; i < count; ++i) {
    const auto e = registry.create();
    registry.emplace<Wolf>(e);
    registry.emplace<Position>(e, Position{12.0f + 2.0f * static_cast<float>(i), 12.0f});
    registry.emplace<Velocity>(e);
  }
}

void tickWolfCooldowns(entt::registry& registry, float dt) {
  for (entt::entity e : registry.view<Wolf>()) {
    auto& wolf = registry.get<Wolf>(e);
    wolf.cooldown = std::max(0.0f, wolf.cooldown - dt);
  }
}

}  // namespace sim
