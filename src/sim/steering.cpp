#include "sim/steering.hpp"

#include <algorithm>
#include <cmath>

#include "sim/tuning.hpp"

namespace sim {

void applyGrassSeek(entt::registry& registry, const Pasture& pasture,
                    const Position& cursor, float dt) {
  const TuningConfig t = tuningFrom(registry);

  for (entt::entity e : registry.view<Sheep, Position, Velocity>()) {
    const auto& pos = registry.get<Position>(e);
    auto& vel = registry.get<Velocity>(e);

    Position target{};
    if (!findNearestGrass(pasture, pos, t.grassSeekMinAmount, target)) continue;

    const float dx = target.x - pos.x;
    const float dz = target.z - pos.z;
    const float dist = std::sqrt(dx * dx + dz * dz);
    if (dist <= t.grassArriveRadius) continue;

    const float cursorDx = pos.x - cursor.x;
    const float cursorDz = pos.z - cursor.z;
    const float cursorDist = std::sqrt(cursorDx * cursorDx + cursorDz * cursorDz);
    const float damping = std::clamp(
        cursorDist / std::max(t.steeringFleeRadius, 0.001f), 0.0f, 1.0f);
    const float approachRadius = std::max(t.grassArriveRadius * 2.0f, 0.001f);
    const float arrivalScale = std::clamp(dist / approachRadius, 0.0f, 1.0f);
    const float weight = t.grassSeekWeight * damping * dt * arrivalScale;

    vel.x += dx / dist * weight;
    vel.z += dz / dist * weight;
  }
}

}  // namespace sim
