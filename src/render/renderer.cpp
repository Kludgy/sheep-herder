#include <cmath>

#include "render/renderer.hpp"

#include "raylib.h"
#include "sim/components.hpp"

namespace render {
namespace {

constexpr float kTileSize = 1.0f;

Vector3 isoProject(float x, float z, float y) {
  return {x * kTileSize, y, z * kTileSize};
}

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
      [&](const sim::Wolf&, const sim::Position& pos) {
        DrawCube(isoProject(pos.x, pos.z, 0.3f), 0.6f, 0.6f, 0.6f,
                 Color{120, 60, 60, 255});
      });
}

}  // namespace

bool Renderer::init(int width, int height, const char* title) {
  width_ = width;
  height_ = height;
  InitWindow(width_, height_, title);
  if (!IsWindowReady()) return false;
  SetTargetFPS(60);

  Camera3D camera{};
  camera.position = {12.0f, 12.0f, 12.0f};
  camera.target = {0.0f, 0.0f, 0.0f};
  camera.up = {0.0f, 1.0f, 0.0f};
  camera.fovy = 30.0f;
  camera.projection = CAMERA_ORTHOGRAPHIC;
  return true;
}

void Renderer::shutdown() {
  if (IsWindowReady()) CloseWindow();
}

sim::CursorSample Renderer::cursorScreenPosition() const {
  const Vector2 mouse = GetMousePosition();
  return sim::CursorSample{mouse.x, mouse.y};
}

sim::Position Renderer::cursorGroundPosition() const {
  // Build a ray from the camera through the mouse position on screen.
  Camera3D cam{};
  cam.position = {12.0f, 12.0f, 12.0f};
  cam.target = {0.0f, 0.0f, 0.0f};
  cam.up = {0.0f, 1.0f, 0.0f};
  cam.fovy = 30.0f;
  cam.projection = CAMERA_ORTHOGRAPHIC;

  const auto sample = cursorScreenPosition();
  const Ray ray = GetScreenToWorldRay({sample.screenX, sample.screenY}, cam);

  // Intersect with the y=0 ground plane: position.y + t * direction.y == 0.
  if (std::abs(ray.direction.y) < 1e-6f) return sim::Position{};
  const float t = -ray.position.y / ray.direction.y;
  return sim::Position{ray.position.x + t * ray.direction.x,
                       ray.position.z + t * ray.direction.z};
}

bool Renderer::shouldClose() const {
  return WindowShouldClose();
}

void Renderer::drawFrame(const sim::World& world) {
  // Raycast the cursor onto the ground plane and push it into the simulation.
  const sim::Position cursor = cursorGroundPosition();
  auto& mutableWorld = const_cast<sim::World&>(world);
  mutableWorld.setCursor(cursor.x, cursor.z);
  const auto& reg = world.registry();

  BeginDrawing();
  ClearBackground(RAYWHITE);

  Camera3D camera{};
  camera.position = {12.0f, 12.0f, 12.0f};
  camera.target = {0.0f, 0.0f, 0.0f};
  camera.up = {0.0f, 1.0f, 0.0f};
  camera.fovy = 30.0f;
  camera.projection = CAMERA_ORTHOGRAPHIC;
  BeginMode3D(camera);

  DrawGrid(20, 1.0f);

  for (entt::entity e : reg.view<sim::Position>()) {
    if (reg.all_of<sim::Player>(e)) {
      drawPlayerMarker(reg, e);
    } else if (reg.all_of<sim::Sheep>(e)) {
      drawSheep(reg, e);
    }
  }
  drawWolves(reg);

  EndMode3D();

  DrawText(TextFormat("Level %d  Grass %.1f  Money %.0f", world.level(),
                      world.grassQuota(), world.money()),
           12, 12, 20, DARKGRAY);

  EndDrawing();
}

}  // namespace render
