#pragma once

#include "sim/world.hpp"

namespace render {

// Draws the whitebox isometric view. Rendering-only; never included by sim.
class Renderer {
 public:
  bool init(int width, int height, const char* title);
  void shutdown();

  // Render one frame of the given world.
  void drawFrame(const sim::World& world);

  // True once the window was asked to close.
  bool shouldClose() const;

 private:
  int width_{1280};
  int height_{720};
};

}  // namespace render
