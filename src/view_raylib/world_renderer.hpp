#pragma once

#include "sim/world.hpp"

namespace view_raylib {

void drawWorld(const sim::World& world);
sim::Position cursorGroundPosition();

}  // namespace view_raylib
