#pragma once

#include <algorithm>
#include <cmath>

#include <entt/entt.hpp>

#include "sim/components.hpp"
#include "sim/pasture.hpp"

namespace sim {

inline constexpr float kGrassSeekWeight = 1.5f;
inline constexpr float kGrassArriveRadius = 0.3f;
inline constexpr float kSteeringFleeRadius = 5.0f;

inline float fleeDamping(const Position& sheep, const Position& cursor) {
  const float dx = sheep.x - cursor.x;
  const float dz = sheep.z - cursor.z;
  const float dist = std::sqrt(dx * dx + dz * dz);
  return std::clamp(dist / kSteeringFleeRadius, 0.0f, 1.0f);
}

// Returns a unit vector toward the nearest grassy tile, or zero when there is
// no suitable tile or the sheep has already arrived at its centre.
inline Velocity grassSeekDirection(const Pasture& pasture, const Position& from) {
  Position target{};
  if (!findNearestGrass(pasture, from, kGrassSeekMinAmount, target)) {
    return Velocity{};
  }

  const float dx = target.x - from.x;
  const float dz = target.z - from.z;
  const float dist = std::sqrt(dx * dx + dz * dz);
  if (dist <= kGrassArriveRadius) return Velocity{};

  return Velocity{dx / dist, dz / dist};
}

void applyGrassSeek(entt::registry& registry, const Pasture& pasture,
                    const Position& cursor, float dt);

}  // namespace sim
