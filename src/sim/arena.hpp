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

}  // namespace sim
