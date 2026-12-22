#pragma once

#include <vector>

#include "sim/ui_contract.hpp"

namespace view_raylib {

void initSoundFx();
void playSoundEvents(const std::vector<sim::SoundEvent>& events);
void shutdownSoundFx();

}  // namespace view_raylib
