#include "view_raylib/tuning_panel.hpp"

#include <string>
#include <string_view>

#include "raylib.h"
#include "imgui.h"
#include "rlImGui.h"

#include "sim/property_grid.hpp"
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

float& tuningValue(sim::TuningConfig& t, int key) {
  using sim::TuningKey;
  switch (static_cast<TuningKey>(key)) {
    case TuningKey::SeparationRadius: return t.separationRadius;
    case TuningKey::AlignmentRadius: return t.alignmentRadius;
    case TuningKey::CohesionRadius: return t.cohesionRadius;
    case TuningKey::SeparationWeight: return t.separationWeight;
    case TuningKey::AlignmentWeight: return t.alignmentWeight;
    case TuningKey::CohesionWeight: return t.cohesionWeight;
    case TuningKey::FleeRadius: return t.fleeRadius;
    case TuningKey::FleeWeight: return t.fleeWeight;
    case TuningKey::GrassSeekWeight: return t.grassSeekWeight;
    case TuningKey::GrassArriveRadius: return t.grassArriveRadius;
    case TuningKey::SteeringFleeRadius: return t.steeringFleeRadius;
    case TuningKey::GrassSeekMinAmount: return t.grassSeekMinAmount;
    case TuningKey::WolfSpeedScale: return t.wolfSpeedScale;
    case TuningKey::WolfCooldown: return t.wolfCooldown;
    case TuningKey::WolfCatchRadius: return t.wolfCatchRadius;
    case TuningKey::StartingMoney: return t.startingMoney;
    case TuningKey::SheepPrice: return t.sheepPrice;
    case TuningKey::PayoutPerLevel: return t.payoutPerLevel;
    case TuningKey::MergeThreshold: return t.mergeThreshold;
    case TuningKey::GrazeSpeedScale: return t.grazeSpeedScale;
    case TuningKey::LevelIntroSeconds: return t.levelIntroSeconds;
    case TuningKey::VelocityDamping: return t.velocityDamping;
    case TuningKey::GrassLockSeconds: return t.grassLockSeconds;
    case TuningKey::WhistleBonusPerLevel: return t.whistleBonusPerLevel;
    case TuningKey::YieldBonusPerLevel: return t.yieldBonusPerLevel;
    case TuningKey::SheepdogSpeed: return t.sheepdogSpeed;
    case TuningKey::SfxMasterVolume: return t.sfxMasterVolume;
    case TuningKey::Count: break;
  }
  return t.sfxMasterVolume;
}

void drawPropertyGrid() {
  std::string_view section;
  for (const sim::PropertyItem& item : sim::kPropertyGrid) {
    if (item.section != section) {
      ImGui::SeparatorText(item.section.data());
      section = item.section;
    }

    if (item.type == sim::PropertyType::Float) {
      addSlider(item.label.data(), static_cast<sim::TuningKey>(item.key),
                tuningValue(tuning, item.key), item.min, item.max);
    } else if (ImGui::Button(item.label.data())) {
      pendingCommands.push_back(sim::UiCommand{
          sim::UiCommand::Type::PreviewSound, 0.0f, 0.0f, 0.0f, item.key});
    }
  }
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
      drawPropertyGrid();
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
