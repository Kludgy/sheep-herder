#include "view_raylib/native_ui.hpp"

#include "view_raylib/tuning_panel.hpp"

#include "raylib.h"

namespace view_raylib {
namespace {

Rectangle buyButtonRect(int screenWidth) {
  return Rectangle{static_cast<float>(screenWidth) - 190.0f, 12.0f,
                   178.0f, 40.0f};
}

constexpr int kUpgradeButtonCount = 3;
const char* const kUpgradeLabels[kUpgradeButtonCount] = {"Whistle", "Yield",
                                                          "Dog"};

Rectangle upgradeButtonRect(int screenWidth, int index) {
  return Rectangle{static_cast<float>(screenWidth) - 190.0f,
                   60.0f + 34.0f * static_cast<float>(index), 178.0f, 28.0f};
}

void drawStateOverlay(const sim::UiSnapshot& snap, int width, int height) {
  if (snap.state == sim::GameState::Playing) return;

  DrawRectangle(0, 0, width, height, Fade(BLACK, 0.5f));

  const auto centered = [width](const char* text, int y, int fontSize) {
    const int x = (width - MeasureText(text, fontSize)) / 2;
    DrawText(text, x, y, fontSize, WHITE);
  };
  const int top = height / 3;

  switch (snap.state) {
    case sim::GameState::TitleScreen:
      centered("Isometric Sheep Herder", top, 32);
      centered("Press SPACE or click to start", top + 60, 24);
      centered("Herd sheep to eat all the grass", top + 110, 24);
      break;
    case sim::GameState::LevelIntro:
      centered(TextFormat("Level %d", snap.level), top, 32);
      centered("Get ready!", top + 60, 24);
      if (snap.wolfCount > 0) {
        centered(TextFormat("Beware: %d wolf(s)", snap.wolfCount),
                 top + 110, 24);
      } else {
        centered("Buy sheep with [B]", top + 110, 24);
      }
      break;
    case sim::GameState::LevelComplete:
      centered("Level Complete!", top, 32);
      centered(TextFormat("Level %d cleared", snap.level), top + 60, 24);
      centered("Press SPACE or click to continue", top + 110, 24);
      break;
    case sim::GameState::GameOver:
      centered("Game Over", top, 32);
      centered("All your sheep were lost", top + 60, 24);
      centered("Press SPACE or click to return to the title", top + 110, 24);
      break;
    case sim::GameState::Playing:
      break;
  }
}

void appendCommand(std::vector<sim::UiCommand>& commands,
                   sim::UiCommand::Type type, float value = 0.0f,
                   int intValue = 0) {
  sim::UiCommand command;
  command.type = type;
  command.value = value;
  command.intValue = intValue;
  commands.push_back(command);
}

}  // namespace

std::vector<sim::UiCommand> pollCommands(const sim::UiSnapshot& snap) {
  std::vector<sim::UiCommand> commands;

  const bool mouseCaptured = tuningCapturesMouse();
  const bool clicked =
      !mouseCaptured && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
  const bool overBuyButton =
      !mouseCaptured &&
      CheckCollisionPointRec(GetMousePosition(), buyButtonRect(GetScreenWidth()));

  int clickedUpgrade = -1;
  if (clicked && snap.state == sim::GameState::Playing) {
    for (int i = 0; i < kUpgradeButtonCount; ++i) {
      if (CheckCollisionPointRec(
              GetMousePosition(), upgradeButtonRect(GetScreenWidth(), i))) {
        clickedUpgrade = i;
        break;
      }
    }
  }

  const bool overHudButton = overBuyButton || clickedUpgrade >= 0;
  if (IsKeyPressed(KEY_SPACE) || (clicked && !overHudButton)) {
    appendCommand(commands, sim::UiCommand::Type::Confirm);
  }
  if (IsKeyPressed(KEY_B) || (clicked && overBuyButton)) {
    appendCommand(commands, sim::UiCommand::Type::BuySheep);
  }
  if (clickedUpgrade >= 0 &&
      snap.money >= static_cast<float>(snap.upgradeCosts[clickedUpgrade])) {
    appendCommand(commands, sim::UiCommand::Type::BuyUpgrade, 0.0f,
                  clickedUpgrade);
  }

  drainTuningCommands(commands);
  return commands;
}

void drawHud(const sim::UiSnapshot& snap) {
  const int width = GetScreenWidth();
  const int height = GetScreenHeight();

  DrawText(TextFormat("Level %d  Grass %.1f  Money %.0f", snap.level,
                      snap.grassRemaining, snap.money),
           12, 12, 20, DARKGRAY);

  int line = 0;
  for (int tier = 1; tier <= 8; ++tier) {
    const int count = snap.tierCounts[tier];
    if (count <= 0) continue;
    DrawText(TextFormat("Tier %d x%d", tier, count), 12, 36 + 22 * line,
             20, DARKGRAY);
    ++line;
  }

  if (snap.state == sim::GameState::Playing) {
    const Rectangle button = buyButtonRect(width);
    const Color fill = snap.canBuySheep ? Color{70, 160, 70, 255}
                                        : Color{150, 150, 150, 255};
    DrawRectangleRec(button, fill);
    DrawRectangleLinesEx(button, 2.0f, DARKGRAY);
    DrawText("Buy Sheep [B]", static_cast<int>(button.x) + 12,
             static_cast<int>(button.y) + 11, 18, WHITE);

    const int levels[kUpgradeButtonCount] = {
        snap.upgrades.whistleLevel, snap.upgrades.yieldLevel,
        snap.upgrades.sheepdogLevel};
    for (int i = 0; i < kUpgradeButtonCount; ++i) {
      const Rectangle upgradeButton = upgradeButtonRect(width, i);
      const bool affordable =
          snap.money >= static_cast<float>(snap.upgradeCosts[i]);
      const Color upgradeFill =
          affordable ? Color{70, 110, 160, 255} : Color{150, 150, 150, 255};
      DrawRectangleRec(upgradeButton, upgradeFill);
      DrawRectangleLinesEx(upgradeButton, 2.0f, DARKGRAY);
      DrawText(TextFormat("%s L%d $%d", kUpgradeLabels[i], levels[i],
                          snap.upgradeCosts[i]),
               static_cast<int>(upgradeButton.x) + 8,
               static_cast<int>(upgradeButton.y) + 6, 16, WHITE);
    }
  }

  drawStateOverlay(snap, width, height);
  drawTuningPanel();
}

void shutdownNativeUi() { shutdownTuningPanel(); }

}  // namespace view_raylib
