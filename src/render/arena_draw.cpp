#include <algorithm>

#include "raylib.h"

#include "render/arena_draw.hpp"
#include "sim/arena.hpp"

namespace render {
namespace {

Color grassColor(float amount) {
  const float t = std::clamp(amount, 0.0f, 1.0f);
  const auto blend = [t](int from, int to) {
    return static_cast<unsigned char>(from + (to - from) * t);
  };

  return Color{blend(196, 64), blend(164, 160), blend(110, 64), 255};
}

}  // namespace

void drawFence() {
  constexpr float h = sim::kArenaHalfExtent;
  constexpr Color kPostColor{110, 75, 40, 255};
  constexpr Color kRailColor{150, 105, 60, 255};

  for (float offset = -h; offset <= h; offset += 2.0f) {
    DrawCube(Vector3{offset, 0.5f, -h}, 0.2f, 1.0f, 0.2f, kPostColor);
    DrawCube(Vector3{offset, 0.5f, h}, 0.2f, 1.0f, 0.2f, kPostColor);
    DrawCube(Vector3{-h, 0.5f, offset}, 0.2f, 1.0f, 0.2f, kPostColor);
    DrawCube(Vector3{h, 0.5f, offset}, 0.2f, 1.0f, 0.2f, kPostColor);
  }

  constexpr float kRailHeights[] = {0.35f, 0.75f};
  for (const float y : kRailHeights) {
    DrawCube(Vector3{0.0f, y, -h}, 2.0f * h, 0.1f, 0.1f, kRailColor);
    DrawCube(Vector3{0.0f, y, h}, 2.0f * h, 0.1f, 0.1f, kRailColor);
    DrawCube(Vector3{-h, y, 0.0f}, 0.1f, 0.1f, 2.0f * h, kRailColor);
    DrawCube(Vector3{h, y, 0.0f}, 0.1f, 0.1f, 2.0f * h, kRailColor);
  }
}

void drawPastureTiles(const sim::Pasture& pasture) {
  for (int iz = 0; iz < sim::kPastureTiles; ++iz) {
    for (int ix = 0; ix < sim::kPastureTiles; ++ix) {
      const sim::Position c = sim::tileCenter(ix, iz);
      DrawCube(Vector3{c.x, -0.05f, c.z}, sim::kPastureTileSize - 0.06f, 0.1f,
               sim::kPastureTileSize - 0.06f,
               grassColor(pasture.tileAmount(ix, iz)));
    }
  }
}

}  // namespace render
