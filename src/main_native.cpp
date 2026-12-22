#include <cstdlib>
#include <string>

#include "raylib.h"
#include "sim/ui_contract.hpp"
#include "sim/world.hpp"
#include "view_raylib/native_ui.hpp"
#include "view_raylib/sound_fx.hpp"
#include "view_raylib/world_renderer.hpp"

namespace {

// Parses --headless-frames=N; returns -1 when the flag is absent.
int parseHeadlessFrames(int argc, char** argv) {
  const std::string prefix = "--headless-frames=";
  for (int i = 1; i < argc; ++i) {
    const std::string arg{argv[i]};
    if (arg.rfind(prefix, 0) == 0) {
      return std::atoi(arg.substr(prefix.size()).c_str());
    }
  }
  return -1;
}

}  // namespace

int main(int argc, char** argv) {
  const int headlessFrames = parseHeadlessFrames(argc, argv);

  sim::World world;
  if (headlessFrames >= 0) {
    world.confirm();
    world.confirm();
    world.tryBuySheep();
  } else {
    world.showTitle();
  }

  InitWindow(1280, 720, "Isometric Sheep Herder");
  if (!IsWindowReady()) return 1;
  SetTargetFPS(60);
  if (headlessFrames < 0) {
    InitAudioDevice();
    view_raylib::initSoundFx();
  }

  int frames = 0;
  while (!WindowShouldClose()) {
    const sim::Position cursor = view_raylib::cursorGroundPosition();
    sim::UiCommand pointer;
    pointer.type = sim::UiCommand::Type::SetPointerWorld;
    pointer.x = cursor.x;
    pointer.z = cursor.z;
    world.dispatch(pointer);

    for (const sim::UiCommand& command :
         view_raylib::pollCommands(world.snapshot())) {
      world.dispatch(command);
    }

    world.update(1.0f / 60.0f);
    const sim::UiSnapshot snap = world.snapshot();
    view_raylib::playSoundEvents(world.drainSoundEvents());

    BeginDrawing();
    ClearBackground(RAYWHITE);
    view_raylib::drawWorld(world);
    view_raylib::drawHud(snap);
    EndDrawing();

    if (headlessFrames >= 0 && ++frames >= headlessFrames) break;
  }

  if (headlessFrames < 0) {
    view_raylib::shutdownSoundFx();
    CloseAudioDevice();
  }
  view_raylib::shutdownNativeUi();
  CloseWindow();
  return 0;
}
