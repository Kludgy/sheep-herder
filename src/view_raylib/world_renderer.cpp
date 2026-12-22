#include "view_raylib/world_renderer.hpp"

#include <algorithm>
#include <cmath>

#include "raylib.h"
#include "sim/arena.hpp"
#include "sim/pasture.hpp"
#include "sim/wolf_ai.hpp"

namespace view_raylib {
namespace {

Color grassColor(float amount) {
  const float t = std::clamp(amount, 0.0f, 1.0f);
  const auto blend = [t](int from, int to) {
    return static_cast<unsigned char>(from + (to - from) * t);
  };

  return Color{blend(196, 64), blend(164, 160), blend(110, 64), 255};
}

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

Camera3D makeCamera() {
  Camera3D camera{};
  camera.position = {12.0f, 12.0f, 12.0f};
  camera.target = {0.0f, 0.0f, 0.0f};
  camera.up = {0.0f, 1.0f, 0.0f};
  camera.fovy = 30.0f;
  camera.projection = CAMERA_ORTHOGRAPHIC;
  return camera;
}

Vector3 isoProject(float x, float z, float y) { return {x, y, z}; }

void drawSheep(const entt::registry& reg, entt::entity e) {
  const auto& pos = reg.get<sim::Position>(e);
  const auto& sheep = reg.get<sim::Sheep>(e);
  const Color tint = sheep.tier >= 4 ? Color{255, 200, 120, 255}
                                     : Color{240, 240, 240, 255};
  DrawCube(isoProject(pos.x, pos.z, 0.25f), 0.5f, 0.5f, 0.5f, tint);
}

void drawPlayerMarker(const entt::registry& reg, entt::entity e) {
  const auto& pos = reg.get<sim::Position>(e);
  DrawCube(isoProject(pos.x, pos.z, 0.15f), 0.3f, 0.3f, 0.3f,
           Color{60, 60, 200, 255});
}

void drawWolves(const entt::registry& reg) {
  reg.view<sim::Wolf, sim::Position>().each(
      [](const sim::Wolf& wolf, const sim::Position& pos) {
        DrawCube(isoProject(pos.x, pos.z, 0.3f), 0.6f, 0.6f, 0.6f,
                 Color{120, 60, 60, 255});
        if (wolf.cooldown > 0.0f) {
          DrawCircle3D(Vector3{pos.x, 0.04f, pos.z}, 0.75f,
                       Vector3{1.0f, 0.0f, 0.0f}, 90.0f,
                       Fade(ORANGE, 0.5f));
        }
      });
}

void drawSheepdogs(const entt::registry& reg) {
  reg.view<sim::Sheepdog, sim::Position>().each(
      [](const sim::Sheepdog&, const sim::Position& pos) {
        constexpr Color kDogColor{139, 90, 43, 255};
        DrawCube(isoProject(pos.x, pos.z, 0.3f), 0.6f, 0.6f, 0.6f,
                 kDogColor);
        DrawCircle3D(Vector3{pos.x, 0.04f, pos.z}, 0.8f,
                     Vector3{1.0f, 0.0f, 0.0f}, 90.0f,
                     Fade(kDogColor, 0.25f));
      });
}

}  // namespace

void drawWorld(const sim::World& world) {
  const auto& reg = world.registry();
  const Camera3D camera = makeCamera();

  BeginMode3D(camera);
  drawPastureTiles(world.pasture());
  drawFence();
  DrawGrid(20, 1.0f);

  if (world.state() == sim::GameState::Playing) {
    const sim::Position cursor = cursorGroundPosition();
    DrawCircle3D(Vector3{cursor.x, 0.03f, cursor.z},
                 world.tuning().fleeRadius, Vector3{1.0f, 0.0f, 0.0f},
                 90.0f, Fade(SKYBLUE, 0.45f));
  }

  for (entt::entity e : reg.view<sim::Position>()) {
    if (reg.all_of<sim::Player>(e)) {
      drawPlayerMarker(reg, e);
    } else if (reg.all_of<sim::Sheep>(e)) {
      drawSheep(reg, e);
    }
  }
  drawWolves(reg);
  drawSheepdogs(reg);

  EndMode3D();
}

sim::Position cursorGroundPosition() {
  const Ray ray = GetScreenToWorldRay(GetMousePosition(), makeCamera());

  // Intersect the cursor ray with the y=0 ground plane.
  if (std::abs(ray.direction.y) < 1e-6f) return sim::Position{};
  const float t = -ray.position.y / ray.direction.y;
  return sim::Position{ray.position.x + t * ray.direction.x,
                       ray.position.z + t * ray.direction.z};
}

}  // namespace view_raylib
