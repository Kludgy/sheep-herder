#include <cmath>

#include "render/arena_draw.hpp"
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

// Single source of truth for the isometric orthographic camera.
Camera3D makeCamera() {
  Camera3D camera{};
  camera.position = {12.0f, 12.0f, 12.0f};
  camera.target = {0.0f, 0.0f, 0.0f};
  camera.up = {0.0f, 1.0f, 0.0f};
  camera.fovy = 30.0f;
  camera.projection = CAMERA_ORTHOGRAPHIC;
  return camera;
}

Rectangle buyButtonRect(int screenWidth) {
  return Rectangle{static_cast<float>(screenWidth) - 190.0f, 12.0f, 178.0f, 40.0f};
}

}  // namespace

bool Renderer::init(int width, int height, const char* title) {
  width_ = width;
  height_ = height;
  InitWindow(width_, height_, title);
  if (!IsWindowReady()) return false;
  SetTargetFPS(60);

  // The camera is built on demand by makeCamera(); nothing to keep here.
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
  const Camera3D cam = makeCamera();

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

bool Renderer::confirmPressed() const {
  return IsKeyPressed(KEY_SPACE) ||
         (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
          !CheckCollisionPointRec(GetMousePosition(), buyButtonRect(width_)));
}

bool Renderer::buyPressed() const {
  return IsKeyPressed(KEY_B) ||
         (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
          CheckCollisionPointRec(GetMousePosition(), buyButtonRect(width_)));
}

DevInput Renderer::devInput() const {
  DevInput input;
  input.addMoney = IsKeyPressed(KEY_F1);
  input.clearGrass = IsKeyPressed(KEY_F2);
  input.jumpToLevel3 = IsKeyPressed(KEY_F3);
  return input;
}

void Renderer::drawHud(const sim::World& world) const {
  DrawText(TextFormat("Level %d  Grass %.1f  Money %.0f", world.level(),
                      world.grassQuota(), world.money()),
           12, 12, 20, DARKGRAY);

  if (world.state() == sim::GameState::Playing) {
    const Rectangle button = buyButtonRect(width_);
    const Color fill = world.canBuySheep() ? Color{70, 160, 70, 255}
                                           : Color{150, 150, 150, 255};
    DrawRectangleRec(button, fill);
    DrawRectangleLinesEx(button, 2.0f, DARKGRAY);
    DrawText("Buy Sheep [B]", static_cast<int>(button.x) + 12,
             static_cast<int>(button.y) + 11, 18, WHITE);

    const int y = height_ - 28;
    DrawText("F1 +$50   F2 clear grass   F3 level 3", 12, y, 16, GRAY);
  }

  drawStateOverlay(world);
}

void Renderer::drawStateOverlay(const sim::World& world) const {
  if (world.state() == sim::GameState::Playing) return;

  DrawRectangle(0, 0, width_, height_, Fade(BLACK, 0.5f));

  const auto centered = [this](const char* text, int y, int fontSize) {
    const int x = (width_ - MeasureText(text, fontSize)) / 2;
    DrawText(text, x, y, fontSize, WHITE);
  };
  const int top = height_ / 3;

  switch (world.state()) {
    case sim::GameState::TitleScreen:
      centered("Isometric Sheep Herder", top, 32);
      centered("Press SPACE or click to start", top + 60, 24);
      centered("Herd sheep to eat all the grass", top + 110, 24);
      break;
    case sim::GameState::LevelIntro:
      centered(TextFormat("Level %d", world.level()), top, 32);
      centered("Get ready!", top + 60, 24);
      if (world.wolfCount() > 0) {
        centered(TextFormat("Beware: %d wolf(s)",
                            static_cast<int>(world.wolfCount())),
                 top + 110, 24);
      } else {
        centered("Buy sheep with [B]", top + 110, 24);
      }
      break;
    case sim::GameState::LevelComplete:
      centered("Level Complete!", top, 32);
      centered(TextFormat("Level %d cleared", world.level()), top + 60, 24);
      centered("Press SPACE or click to continue", top + 110, 24);
      break;
    case sim::GameState::GameOver:
      centered("Game Over", top, 32);
      centered("All your sheep were lost", top + 60, 24);
      centered("Press SPACE or click to return to the title", top + 110, 24);
      break;
    case sim::GameState::Playing:
      break;
  }
}

void Renderer::drawFrame(const sim::World& world) {
  // Rendering-only: the caller owns pushing cursor input into the simulation.
  const auto& reg = world.registry();

  BeginDrawing();
  ClearBackground(RAYWHITE);

  const Camera3D camera = makeCamera();
  BeginMode3D(camera);

  render::drawPastureTiles(world.pasture());
  render::drawFence();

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

  drawHud(world);

  EndDrawing();
}

}  // namespace render
