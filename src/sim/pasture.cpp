#include "sim/pasture.hpp"

#include <algorithm>
#include <limits>

namespace sim {

float Pasture::graze(float x, float z, float units) {
  if (units <= 0.0f) return 0.0f;

  float& a = tiles[tileCoord(z) * kPastureTiles + tileCoord(x)];
  const float taken = std::min(a, units / capacity);
  a -= taken;
  return taken * capacity;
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

  if (!found) return false;
  outCenter = bestCenter;
  return true;
}

}  // namespace sim
