#pragma once

#include <algorithm>
#include <array>
#include <cmath>

#include "sim/arena.hpp"
#include "sim/components.hpp"

namespace sim {

// The pasture is a square grid of grass tiles covering the arena. Each tile
// holds an amount in 0..1; multiplying by `capacity` yields real grass units, so
// higher levels simply hold more grass per tile instead of changing the layout.
inline constexpr int kPastureTiles = 10;
inline constexpr float kPastureTileSize = 2.0f;

// A level counts as finished once the summed tile amounts drop to this value.
inline constexpr float kGrassCompleteThreshold = 0.01f;

// Tiles at or below this amount are not worth steering toward.
inline constexpr float kGrassSeekMinAmount = 0.1f;

struct Pasture {
  // Grass units held by a completely full tile.
  float capacity{1.0f};
  std::array<float, kPastureTiles * kPastureTiles> tiles{};

  Pasture() { tiles.fill(1.0f); }

  // Refills every tile and sets how many grass units a full tile is worth.
  void reset(float newCapacity) {
    capacity = std::max(newCapacity, 0.001f);
    tiles.fill(1.0f);
  }

  // Maps one world axis coordinate to a tile index in [0, kPastureTiles).
  static int tileCoord(float v) {
    return std::clamp(static_cast<int>(std::floor((v + kArenaHalfExtent) / kPastureTileSize)),
                      0, kPastureTiles - 1);
  }

  float tileAmount(int ix, int iz) const { return tiles[iz * kPastureTiles + ix]; }

  void setTileAmount(int ix, int iz, float a) {
    tiles[iz * kPastureTiles + ix] = std::clamp(a, 0.0f, 1.0f);
  }

  // Tile amount under an arbitrary world position (clamped into the arena).
  float amountAt(float x, float z) const { return tileAmount(tileCoord(x), tileCoord(z)); }

  void clear() { tiles.fill(0.0f); }

  // Sum of all tile amounts, in 0..kPastureTiles^2.
  float totalRemaining() const {
    float sum = 0.0f;
    for (const float a : tiles) sum += a;
    return sum;
  }

  // The same figure expressed in grass units rather than tile fractions.
  float totalUnits() const { return totalRemaining() * capacity; }

  bool depleted() const { return totalRemaining() <= kGrassCompleteThreshold; }

  // Defined in src/sim/pasture.cpp by a later task. Do not call yet.
  float graze(float x, float z, float units);
};

// World-space centre of the given tile.
inline Position tileCenter(int ix, int iz) {
  return Position{-kArenaHalfExtent + (ix + 0.5f) * kPastureTileSize,
                  -kArenaHalfExtent + (iz + 0.5f) * kPastureTileSize};
}

// Defined in src/sim/pasture.cpp by a later task. Do not call yet.
bool findNearestGrass(const Pasture& pasture, const Position& from, float minAmount,
                      Position& outCenter);

}  // namespace sim
