#pragma once

#include <array>
#include <vector>

#include "sim/components.hpp"
#include "sim/game_state.hpp"
#include "sim/tuning.hpp"
#include "sim/upgrades.hpp"

namespace sim {

enum class SoundId {
  BuySheep, MergeSheep, GrazeTick, SheepBaa, WolfGrowl, WolfCatch,
  LevelComplete, GameOver, BuyUpgrade, SheepdogBark
};

struct SoundEvent {
  SoundId id;
  int tier{1};
  float pan{0.0f};
};

struct UiSnapshot {
  GameState state{GameState::Playing};
  int level{1};
  float money{0};
  float lastPayout{0};
  float grassRemaining{0};
  float grassCapacity{0};
  int sheepCount{0};
  int wolfCount{0};
  bool canBuySheep{false};
  int sheepPrice{0};
  TuningConfig tuning{};
  UpgradeState upgrades{};
  std::array<int, 3> upgradeCosts{15, 15, 15};
  FlockCounts tierCounts{};
  std::vector<SoundEvent> events;
};

struct UiCommand {
  enum class Type {
    Confirm,
    BuySheep,
    SetPointerWorld,
    DevAddMoney,
    DevClearGrass,
    DevJumpLevel,
    SetTuning,
    BuyUpgrade = 7,
    PreviewSound = 8
  };

  Type type{Type::Confirm};
  float x{0};
  float z{0};
  float value{0};
  int intValue{0};
};

  // intValue is the level for DevJumpLevel, the tuning key for SetTuning,
  // the upgrade ID for BuyUpgrade, and the SoundId for PreviewSound;
  // value is the money or tuning value.
}  // namespace sim
