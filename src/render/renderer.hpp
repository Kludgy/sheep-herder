#pragma once

#include "sim/components.hpp"
#include "sim/world.hpp"

namespace render {

struct DevInput {
  bool addMoney{false};
  bool clearGrass{false};
  bool jumpToLevel3{false};
};

// Draws the whitebox isometric view. Rendering-only; never included by sim.
class Renderer {
 public:
  bool init(int width, int height, const char* title);
  void shutdown();

  // Render one frame of the given world.
  void drawFrame(const sim::World& world);

  // True once the window was asked to close.
  bool shouldClose() const;

  // Screen-space position of the mouse cursor, in pixels from the top-left.
  sim::CursorSample cursorScreenPosition() const;

  // Raycasts the current mouse position onto the y=0 ground plane.
  sim::Position cursorGroundPosition() const;

  bool confirmPressed() const;
  bool buyPressed() const;
  DevInput devInput() const;

 private:
  // Draws the 2D overlay (level / grass / money) on top of the 3D view.
  void drawHud(const sim::World& world) const;
  void drawStateOverlay(const sim::World& world) const;
  int width_{1280};
  int height_{720};
};

}  // namespace render
