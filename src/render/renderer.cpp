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
  const auto& pos = reg.get<Position>(e);
  const auto& sheep = reg.get<Sheep>(e);
  const Color tint = sheep.tier >= 4 ? Color{255, 200, 120, 255}
                                     : Color{240, 240, 240, 255};
  DrawCube(isoProject(pos.x, pos.z, 0.25f), 0.5f, 0.5f, 0.5f, tint);
}

void drawWolves(const entt::registry& reg) {
  for (const auto [e, wolf] : reg.each<const Wolf, const Position>()) {
    (void)wolf;
    DrawCube(isoProject(wolf.x, wolf.z, 0.3f), 0.6f, 0.6f, 0.6f,
             Color{120, 60, 60, 255});
  }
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
  SetCameraMode(camera, CAMERA_CUSTOM);
  return true;
}

void Renderer::shutdown() {
  if (IsWindowReady()) CloseWindow();
}

bool Renderer::shouldClose() const {
  return WindowShouldClose();
}

void Renderer::drawFrame(const sim::World& world) {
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

  for (const auto [e, pos] : reg.each<const Position>()) {
    (void)pos;
    if (reg.all<Sheep>(e)) drawSheep(reg, e);
  }
  drawWolves(reg);

  EndMode3D();

  DrawText(TextFormat("Level %d  Grass %.1f  Money %.0f", world.level(),
                      world.grassQuota(), world.money()),
           12, 12, 20, DARKGRAY);

  EndDrawing();
}

}  // namespace render
