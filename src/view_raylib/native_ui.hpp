#pragma once

#include <vector>

#include "sim/ui_contract.hpp"

namespace view_raylib {

std::vector<sim::UiCommand> pollCommands(const sim::UiSnapshot& snap);
void drawHud(const sim::UiSnapshot& snap);
void shutdownNativeUi();

}  // namespace view_raylib
