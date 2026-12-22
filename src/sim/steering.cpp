#include "sim/steering.hpp"

namespace sim {

void applyGrassSeek(entt::registry& registry, const Pasture& pasture,
                    const Position& cursor, float dt) {
  for (entt::entity e : registry.view<Sheep, Position, Velocity>()) {
    const auto& pos = registry.get<Position>(e);
    auto& vel = registry.get<Velocity>(e);

    const Velocity dir = grassSeekDirection(pasture, pos);
    const float w = kGrassSeekWeight * fleeDamping(pos, cursor);
    vel.x += dir.x * w * dt;
    vel.z += dir.z * w * dt;
  }
}

}  // namespace sim
