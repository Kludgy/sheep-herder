#pragma once

#include <vector>

#include "sim/components.hpp"
#include "sim/game_state.hpp"
#include "sim/tuning.hpp"

namespace sim {

enum class SoundId { BuySheep, MergeSheep, GrazeTick, SheepBaa, WolfGrowl, WolfCatch, LevelComplete, GameOver };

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
    SetTuning
  };

  Type type{Type::Confirm};
  float x{0};
  float z{0};
  float value{0};
  int intValue{0};
};

// intValue is the level for DevJumpLevel and the tuning key for SetTuning;
// value is the money or tuning value.
}  // namespace sim
