#pragma once

#include <algorithm>

#include <entt/entt.hpp>

#include "sim/components.hpp"

namespace sim {

// Half-width of the square playable field on both X and Z.
inline constexpr float kArenaHalfExtent = 10.0f;

// Clamps a world position into [-kArenaHalfExtent, kArenaHalfExtent].
inline Position clampToArena(const Position& p) {
  return Position{std::clamp(p.x, -kArenaHalfExtent, kArenaHalfExtent),
                  std::clamp(p.z, -kArenaHalfExtent, kArenaHalfExtent)};
}

// True when the position lies within the arena bounds (inclusive).
inline bool isInsideArena(const Position& p) {
  return p.x >= -kArenaHalfExtent && p.x <= kArenaHalfExtent && p.z >= -kArenaHalfExtent &&
         p.z <= kArenaHalfExtent;
}

// Clamps every sheep and wolf into the arena. Only the velocity component that
// was pushing an actor out of bounds is zeroed, so tangential motion survives.
// Velocity is optional: actors without one are simply repositioned. Entities are
// never created or destroyed here.
inline void clampActorsToArena(entt::registry& registry) {
  for (entt::entity e : registry.view<Sheep, Position>()) {
    auto& pos = registry.get<Position>(e);
    const Position c = clampToArena(pos);

    if (c.x != pos.x) {
      pos.x = c.x;
      if (Velocity* vel = registry.try_get<Velocity>(e)) vel->x = 0.0f;
    }
    if (c.z != pos.z) {
      pos.z = c.z;
      if (Velocity* vel = registry.try_get<Velocity>(e)) vel->z = 0.0f;
    }
  }

  for (entt::entity e : registry.view<Wolf, Position>()) {
    auto& pos = registry.get<Position>(e);
    const Position c = clampToArena(pos);

    if (c.x != pos.x) {
      pos.x = c.x;
      if (Velocity* vel = registry.try_get<Velocity>(e)) vel->x = 0.0f;
    }
    if (c.z != pos.z) {
      pos.z = c.z;
      if (Velocity* vel = registry.try_get<Velocity>(e)) vel->z = 0.0f;
    }
  }
}

}  // namespace sim
