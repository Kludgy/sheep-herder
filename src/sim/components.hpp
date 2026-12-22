#pragma once

#include <array>
#include <cstdint>

namespace sim {

inline constexpr int kMaxSheepTier = 24;
using FlockCounts = std::array<int, kMaxSheepTier + 1>;  // Index 0 is unused.

// World-space position on the ground plane (y is up, so xz is the plane).
struct Position {
  float x{0.0f};
  float z{0.0f};
};

// Planar velocity used by the flocking and flee behaviours.
struct Velocity {
  float x{0.0f};
  float z{0.0f};
};

 // Tier 1 sheep graze at 1.0x; tier N grazes at 2^(N-1).
struct Sheep {
  int tier{1};
  float grazeSpeed{1.0f};
  int targetTileX{-1};
  int targetTileZ{-1};
  float targetLockTimer{0.0f};
};

// Wolves only exist from level 3 onward and cycle through hunt/cooldown.
struct Wolf {
  float speed{3.0f};
  float cooldown{0.0f};  // seconds remaining before it may hunt again
};

// Screen-space sample of the mouse cursor, in pixels from the top-left corner.
struct CursorSample {
  float screenX{0.0f};
  float screenY{0.0f};
};

// Marker for anything the player controls (the cursor raycast target).
struct Player {};

}  // namespace sim
