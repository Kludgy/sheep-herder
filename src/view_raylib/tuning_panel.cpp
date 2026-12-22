#include "view_raylib/tuning_panel.hpp"

#include "raylib.h"
#include "imgui.h"
#include "rlImGui.h"

#include "sim/tuning.hpp"

namespace view_raylib {
namespace {

bool visible = false;
bool isSetup = false;
sim::TuningConfig tuning{};
std::vector<sim::UiCommand> pendingCommands;

void addSlider(const char* label, sim::TuningKey key, float& value,
               float min, float max) {
  if (!ImGui::SliderFloat(label, &value, min, max)) return;

  pendingCommands.push_back(sim::UiCommand{
      sim::UiCommand::Type::SetTuning, 0.0f, 0.0f, value,
      static_cast<int>(key)});
}

void drawSliders() {
  using sim::TuningKey;

  addSlider("Separation radius", TuningKey::SeparationRadius,
            tuning.separationRadius, 0.0f, 20.0f);
  addSlider("Alignment radius", TuningKey::AlignmentRadius,
            tuning.alignmentRadius, 0.0f, 20.0f);
  addSlider("Cohesion radius", TuningKey::CohesionRadius,
            tuning.cohesionRadius, 0.0f, 30.0f);
  addSlider("Separation weight", TuningKey::SeparationWeight,
            tuning.separationWeight, 0.0f, 10.0f);
  addSlider("Alignment weight", TuningKey::AlignmentWeight,
            tuning.alignmentWeight, 0.0f, 10.0f);
  addSlider("Cohesion weight", TuningKey::CohesionWeight,
            tuning.cohesionWeight, 0.0f, 10.0f);
  addSlider("Flee radius", TuningKey::FleeRadius, tuning.fleeRadius,
            0.0f, 20.0f);
  addSlider("Flee weight", TuningKey::FleeWeight, tuning.fleeWeight,
            0.0f, 10.0f);
  addSlider("Grass seek weight", TuningKey::GrassSeekWeight,
            tuning.grassSeekWeight, 0.0f, 10.0f);
  addSlider("Grass arrive radius", TuningKey::GrassArriveRadius,
            tuning.grassArriveRadius, 0.0f, 5.0f);
  addSlider("Steering flee radius", TuningKey::SteeringFleeRadius,
            tuning.steeringFleeRadius, 0.0f, 20.0f);
  addSlider("Grass seek minimum", TuningKey::GrassSeekMinAmount,
            tuning.grassSeekMinAmount, 0.0f, 1.0f);
  addSlider("Wolf speed scale", TuningKey::WolfSpeedScale,
            tuning.wolfSpeedScale, 0.0f, 10.0f);
  addSlider("Wolf cooldown", TuningKey::WolfCooldown, tuning.wolfCooldown,
            0.0f, 60.0f);
  addSlider("Wolf catch radius", TuningKey::WolfCatchRadius,
            tuning.wolfCatchRadius, 0.0f, 5.0f);
  addSlider("Starting money", TuningKey::StartingMoney,
            tuning.startingMoney, 0.0f, 1000.0f);
  addSlider("Sheep price", TuningKey::SheepPrice, tuning.sheepPrice,
            1.0f, 100.0f);
  addSlider("Payout per level", TuningKey::PayoutPerLevel,
            tuning.payoutPerLevel, 0.0f, 1000.0f);
  addSlider("Merge threshold", TuningKey::MergeThreshold,
            tuning.mergeThreshold, 2.0f, 100.0f);
  addSlider("Graze speed scale", TuningKey::GrazeSpeedScale,
            tuning.grazeSpeedScale, 0.0f, 10.0f);
  addSlider("Level intro seconds", TuningKey::LevelIntroSeconds,
            tuning.levelIntroSeconds, 0.0f, 10.0f);
}

}  // namespace

void drawTuningPanel() {
  if (IsKeyPressed(KEY_F4)) visible = !visible;

  if (!isSetup) {
    rlImGuiSetup(true);
    isSetup = true;
  }

  rlImGuiBegin();
  if (visible) {
    if (ImGui::Begin("Tuning", &visible)) {
      drawSliders();
    }
    ImGui::End();
  }
  rlImGuiEnd();
}

void drainTuningCommands(std::vector<sim::UiCommand>& out) {
  out.insert(out.end(), pendingCommands.begin(), pendingCommands.end());
  pendingCommands.clear();
}

bool tuningCapturesMouse() {
  return isSetup && ImGui::GetIO().WantCaptureMouse;
}

void shutdownTuningPanel() {
  if (isSetup) {
    rlImGuiShutdown();
    isSetup = false;
  }
  visible = false;
  pendingCommands.clear();
}

}  // namespace view_raylib
