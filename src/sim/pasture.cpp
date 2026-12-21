#include "sim/pasture.hpp"

#include <algorithm>

namespace sim {

float Pasture::graze(float x, float z, float units) {
  if (units <= 0.0f) return 0.0f;

  float& a = tiles[tileCoord(z) * kPastureTiles + tileCoord(x)];
  const float taken = std::min(a, units / capacity);
  a -= taken;
  return taken * capacity;
}

}  // namespace sim
