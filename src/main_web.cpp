#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

#include "raylib.h"
#include "sim/ui_contract.hpp"
#include "sim/world.hpp"
#include "view_raylib/sound_fx.hpp"
#include "view_raylib/world_renderer.hpp"

sim::World& webWorld() {
  static sim::World world;
  return world;
}

namespace {

int gCanvasWidth = 1280;
int gCanvasHeight = 720;

void syncCanvasSize() {
  double cssWidth = 0.0;
  double cssHeight = 0.0;
  if (emscripten_get_element_css_size("#canvas", &cssWidth, &cssHeight) != EMSCRIPTEN_RESULT_SUCCESS) {
    return;
  }
  const int w = static_cast<int>(cssWidth);
  const int h = static_cast<int>(cssHeight);
  if (w > 0 && h > 0 && (w != gCanvasWidth || h != gCanvasHeight)) {
    gCanvasWidth = w;
    gCanvasHeight = h;
    SetWindowSize(gCanvasWidth, gCanvasHeight);
  }
}

void updateFrame() {
  if (!IsAudioDeviceReady() &&
      (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || GetKeyPressed() != 0)) {
    InitAudioDevice();
    view_raylib::initSoundFx();
  }

  syncCanvasSize();

  sim::World& world = webWorld();
  const sim::Position cursor = view_raylib::cursorGroundPosition();
  world.dispatch(sim::UiCommand{sim::UiCommand::Type::SetPointerWorld, cursor.x, cursor.z, 0.0f, 0});

  float dt = GetFrameTime();
  if (dt <= 0.0f || dt > 0.1f) {
    dt = 1.0f / 60.0f;
  }
  world.update(dt);
  view_raylib::playSoundEvents(world.snapshot().events);

  BeginDrawing();
  ClearBackground(RAYWHITE);
  view_raylib::drawWorld(world);
  EndDrawing();
}

}  // namespace

int main() {
  webWorld().showTitle();

  InitWindow(gCanvasWidth, gCanvasHeight, "Isometric Sheep Herder");
  if (!IsWindowReady()) {
    return 1;
  }
  syncCanvasSize();

  emscripten_set_main_loop(updateFrame, 0, 1);
  return 0;
}
