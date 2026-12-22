#include "raylib.h"

#include "render/arena_draw.hpp"
#include "sim/arena.hpp"

namespace render {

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

}  // namespace render
