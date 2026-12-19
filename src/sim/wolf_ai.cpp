#include "sim/wolf_ai.hpp"

namespace sim {

void spawnWolfEntities(entt::registry& registry, int count) {
  for (int i = 0; i < count; ++i) {
    const auto e = registry.create();
    registry.emplace<Wolf>(e);
    registry.emplace<Position>(e, Position{12.0f + 2.0f * static_cast<float>(i), 12.0f});
    registry.emplace<Velocity>(e);
  }
}

}  // namespace sim
