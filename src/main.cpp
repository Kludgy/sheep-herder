#include <cstdlib>
#include <string>

#include "render/renderer.hpp"
#include "sim/world.hpp"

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

  render::Renderer renderer;
  if (!renderer.init(1280, 720, "Isometric Sheep Herder")) {
    return 1;
  }

  const float dt = 1.0f / 60.0f;
  int frames = 0;
  while (!renderer.shouldClose()) {
    // Raycast the mouse onto the ground plane and feed it to the simulation.
    const sim::Position cursor = renderer.cursorGroundPosition();
    world.setCursor(cursor.x, cursor.z);
    if (renderer.confirmPressed()) world.confirm();
    if (renderer.buyPressed()) world.tryBuySheep();

    const render::DevInput dev = renderer.devInput();
    if (dev.addMoney) world.addMoney(50.0f);
    if (dev.clearGrass) world.clearGrass();
    if (dev.jumpToLevel3) world.devJumpToLevel(3);

    world.update(dt);
    renderer.drawFrame(world);
    if (headlessFrames >= 0 && ++frames >= headlessFrames) break;
  }

  renderer.shutdown();
  return 0;
}
