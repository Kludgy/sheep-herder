#pragma once

#include <vector>

#include "sim/ui_contract.hpp"

namespace view_raylib {

void drawTuningPanel();
void drainTuningCommands(std::vector<sim::UiCommand>& out);
bool tuningCapturesMouse();
void shutdownTuningPanel();

}  // namespace view_raylib
