#include "view_raylib/tuning_panel.hpp"

#include <string>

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

void drawDevActions() {
  ImGui::Text("Dev Actions");
  if (ImGui::Button("Add $50 [F1]")) {
    pendingCommands.push_back(sim::UiCommand{
        sim::UiCommand::Type::DevAddMoney, 0.0f, 0.0f, 50.0f, 0});
  }
  ImGui::SameLine();
  if (ImGui::Button("Clear Grass [F2]")) {
    pendingCommands.push_back(sim::UiCommand{
        sim::UiCommand::Type::DevClearGrass, 0.0f, 0.0f, 0.0f, 0});
  }
  ImGui::SameLine();
  if (ImGui::Button("Level 3 [F3]")) {
    pendingCommands.push_back(sim::UiCommand{
        sim::UiCommand::Type::DevJumpLevel, 0.0f, 0.0f, 0.0f, 3});
  }
}

void appendDefault(std::string& text, const char* name, float value) {
  text += name;
  text += " = ";
  text += std::to_string(value);
  text += ";\n";
}

void copyCppDefaults() {
  std::string text;
  appendDefault(text, "separationRadius", tuning.separationRadius);
  appendDefault(text, "alignmentRadius", tuning.alignmentRadius);
  appendDefault(text, "cohesionRadius", tuning.cohesionRadius);
  appendDefault(text, "separationWeight", tuning.separationWeight);
  appendDefault(text, "alignmentWeight", tuning.alignmentWeight);
  appendDefault(text, "cohesionWeight", tuning.cohesionWeight);
  appendDefault(text, "fleeRadius", tuning.fleeRadius);
  appendDefault(text, "fleeWeight", tuning.fleeWeight);
  appendDefault(text, "grassSeekWeight", tuning.grassSeekWeight);
  appendDefault(text, "grassArriveRadius", tuning.grassArriveRadius);
  appendDefault(text, "steeringFleeRadius", tuning.steeringFleeRadius);
  appendDefault(text, "grassSeekMinAmount", tuning.grassSeekMinAmount);
  appendDefault(text, "wolfSpeedScale", tuning.wolfSpeedScale);
  appendDefault(text, "wolfCooldown", tuning.wolfCooldown);
  appendDefault(text, "wolfCatchRadius", tuning.wolfCatchRadius);
  appendDefault(text, "startingMoney", tuning.startingMoney);
  appendDefault(text, "sheepPrice", tuning.sheepPrice);
  appendDefault(text, "payoutPerLevel", tuning.payoutPerLevel);
  appendDefault(text, "mergeThreshold", tuning.mergeThreshold);
  appendDefault(text, "grazeSpeedScale", tuning.grazeSpeedScale);
  appendDefault(text, "levelIntroSeconds", tuning.levelIntroSeconds);
  SetClipboardText(text.c_str());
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

  if (visible && !ImGui::GetIO().WantTextInput) {
    if (IsKeyPressed(KEY_F1)) {
      pendingCommands.push_back(sim::UiCommand{
          sim::UiCommand::Type::DevAddMoney, 0.0f, 0.0f, 50.0f, 0});
    }
    if (IsKeyPressed(KEY_F2)) {
      pendingCommands.push_back(sim::UiCommand{
          sim::UiCommand::Type::DevClearGrass, 0.0f, 0.0f, 0.0f, 0});
    }
    if (IsKeyPressed(KEY_F3)) {
      pendingCommands.push_back(sim::UiCommand{
          sim::UiCommand::Type::DevJumpLevel, 0.0f, 0.0f, 0.0f, 3});
    }
  }

  if (!isSetup) {
    rlImGuiSetup(true);
    isSetup = true;
  }

  rlImGuiBegin();
  if (visible) {
    if (ImGui::Begin("Tuning", &visible)) {
      drawDevActions();
      drawSliders();
      if (ImGui::Button("Copy C++ Defaults")) copyCppDefaults();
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
