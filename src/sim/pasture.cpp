#include "sim/pasture.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace sim {

float Pasture::graze(float x, float z, float units) {
  if (units <= 0.0f) return 0.0f;

  float& a = tiles[tileCoord(z) * kPastureTiles + tileCoord(x)];
  const float taken = std::min(a, units / capacity);
  a -= taken;
  return taken * capacity;
}

bool findBestGrassPatch(const Pasture& pasture, const Position& from, float minAmount,
                        Position& outCenter) {
  float bestScore = 0.0f;
  Position bestCenter{};
  bool found = false;

  for (int iz = 0; iz < kPastureTiles; ++iz) {
    for (int ix = 0; ix < kPastureTiles; ++ix) {
      const float amount = pasture.tileAmount(ix, iz);
      if (amount <= 0.0f || amount <= minAmount) continue;

      const Position center = tileCenter(ix, iz);
      const float dx = center.x - from.x;
      const float dz = center.z - from.z;
      const float distance = std::sqrt(dx * dx + dz * dz);
      const float score = amount / (distance + 1.0f);

      if (!found || score > bestScore) {
        bestScore = score;
        bestCenter = center;
        found = true;
      }
    }
  }

  if (!found) return false;
  outCenter = bestCenter;
  return true;
}

bool findNearestGrass(const Pasture& pasture, const Position& from, float minAmount,
                      Position& outCenter) {
  float bestDistSq = std::numeric_limits<float>::max();
  Position bestCenter{};
  bool found = false;

  for (int iz = 0; iz < kPastureTiles; ++iz) {
    for (int ix = 0; ix < kPastureTiles; ++ix) {
      if (pasture.tileAmount(ix, iz) <= minAmount) continue;

      const Position center = tileCenter(ix, iz);
      const float dx = center.x - from.x;
      const float dz = center.z - from.z;
      const float distSq = dx * dx + dz * dz;
      if (distSq < bestDistSq) {
        bestDistSq = distSq;
        bestCenter = center;
        found = true;
      }
    }
  }

  if (found) {
    outCenter = bestCenter;
    return true;
  }

  // No tile exceeds the steering threshold. Attract sheep to the richest
  // remaining tile instead, using distance to break equal-amount ties.
  float bestAmount{0.0f};
  float fallbackDistSq = std::numeric_limits<float>::max();
  Position fallbackCenter{};
  bool fallbackFound = false;

  for (int iz = 0; iz < kPastureTiles; ++iz) {
    for (int ix = 0; ix < kPastureTiles; ++ix) {
      const float amount = pasture.tileAmount(ix, iz);
      if (amount <= 0.0f) continue;

      const Position center = tileCenter(ix, iz);
      const float dx = center.x - from.x;
      const float dz = center.z - from.z;
      const float distSq = dx * dx + dz * dz;
      if (!fallbackFound || amount > bestAmount ||
          (amount == bestAmount && distSq < fallbackDistSq)) {
        bestAmount = amount;
        fallbackDistSq = distSq;
        fallbackCenter = center;
        fallbackFound = true;
      }
    }
  }

  if (!fallbackFound) return false;
  outCenter = fallbackCenter;
  return true;
}

}  // namespace sim
