#pragma once

#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>

#include <entt/entt.hpp>

#include "sim/components.hpp"
#include "sim/game_state.hpp"
#include "sim/pasture.hpp"
#include "sim/tuning.hpp"
#include "sim/ui_contract.hpp"

namespace sim {

inline constexpr float kStartingMoney = 10.0f;

// Tunables for the incremental herding loop.
struct LevelConfig {
  int level{1};
  float grassQuota{100.0f};
  float payout{10.0f};
  int sheepPrice{5};
  int wolves{0};  // max(0, level - 2)
};

// Headless simulation state. This header must never pull in raylib.
class World {
 public:
  World() = default;

  // Game-state queries and transitions.
  GameState state() const { return state_; }
  float introTimer() const { return introTimer_; }
  bool hadSheepThisLevel() const { return hadSheep_; }
  void showTitle() { state_ = GameState::TitleScreen; }

  void resetRun() {
    money_ = tuning_.startingMoney;
    lastPayout_ = 0.0f;
    upgrades_ = UpgradeState{};
    flockByTier_.fill(0);
    startLevel(1);
  }

  void confirm() {
    switch (state_) {
      case GameState::TitleScreen:
        resetRun();
        state_ = GameState::LevelIntro;
        introTimer_ = tuning_.levelIntroSeconds;
        break;
      case GameState::LevelIntro:
        state_ = GameState::Playing;
        break;
      case GameState::Playing:
        break;
      case GameState::LevelComplete:
        startLevel(level_ + 1);
        state_ = GameState::LevelIntro;
        introTimer_ = tuning_.levelIntroSeconds;
        break;
      case GameState::GameOver:
        state_ = GameState::TitleScreen;
        break;
    }
  }

  // Advance the simulation by dt seconds.
  void update(float dt);

  // Level / economy queries.
  int level() const { return level_; }
  float grassQuota() const { return pasture_.totalUnits(); }
  float money() const { return money_; }
  float lastPayout() const { return lastPayout_; }
  const TuningConfig& tuning() const { return tuning_; }
  bool levelComplete() const { return pasture_.depleted(); }

  // Pasture accessors and temporary helper to clear all grass.
  const Pasture& pasture() const { return pasture_; }
  Pasture& pasture() { return pasture_; }
  void clearGrass() { pasture_.clear(); }

  // Flock queries.
  std::size_t sheepCount() const;
  std::size_t sheepCountOfTier(int tier) const;
  std::size_t wolfCount() const;
  const FlockCounts& flockByTier() const { return flockByTier_; }

  // Cursor position on the ground plane, updated each frame by the game layer.
  void setCursor(float x, float z);
  sim::Position cursorPosition() const { return cursor_; }

  // True when money >= config_.sheepPrice (tier-1 price).
  bool canBuySheep() const;

  UiSnapshot snapshot() const {
    UiSnapshot snap;
    snap.state = state_;
    snap.level = level_;
    snap.money = money_;
    snap.lastPayout = lastPayout_;
    snap.grassRemaining = pasture_.totalUnits();
    snap.grassCapacity = pasture_.capacity * kPastureTiles * kPastureTiles;
    snap.sheepCount = static_cast<int>(sheepCount());
    snap.wolfCount = static_cast<int>(wolfCount());
    snap.canBuySheep = canBuySheep();
    snap.sheepPrice = static_cast<int>(tuning_.sheepPrice);
    snap.tuning = tuning_;
    snap.upgrades = upgrades_;
    for (int i = 0; i < static_cast<int>(UpgradeId::Count); ++i) {
      snap.upgradeCosts[i] = upgradeCost(upgrades_, static_cast<UpgradeId>(i));
    }
    for (int tier = 1; tier <= kMaxSheepTier; ++tier) {
      snap.tierCounts[tier] = static_cast<int>(sheepCountOfTier(tier));
    }
    return snap;
  }

  std::vector<SoundEvent> drainSoundEvents() {
    std::vector<SoundEvent> events = std::move(pendingSounds_);
    pendingSounds_.clear();
    return events;
  }

  void dispatch(const UiCommand& c) {
    switch (c.type) {
      case UiCommand::Type::Confirm:
        confirm();
        break;
      case UiCommand::Type::BuySheep:
        tryBuySheep();
        break;
      case UiCommand::Type::SetPointerWorld:
        setCursor(c.x, c.z);
        break;
      case UiCommand::Type::DevAddMoney:
        addMoney(c.value);
        break;
      case UiCommand::Type::DevClearGrass:
        clearGrass();
        break;
      case UiCommand::Type::DevJumpLevel:
        devJumpToLevel(std::max(1, c.intValue));
        break;
      case UiCommand::Type::SetTuning:
        setTuning(tuning_, static_cast<TuningKey>(c.intValue), c.value);
        break;
      case UiCommand::Type::BuyUpgrade: {
        const auto id = static_cast<UpgradeId>(c.intValue);
        if (c.intValue >= 0 && c.intValue < static_cast<int>(UpgradeId::Count) &&
            purchaseUpgrade(upgrades_, id, money_)) {
          pushSound(SoundId::BuyUpgrade);
        }
        break;
      }
      case UiCommand::Type::PreviewSound:
        pushSound(static_cast<SoundId>(c.intValue));
        break;
    }
  }

  // Mutators used by the game layer.
  void startLevel(int level);
  void buySheep(int tier);
  void addMoney(float amount);

  bool tryBuySheep() {
    if (state_ != GameState::Playing || !canBuySheep()) return false;
    buySheep(1);
    return true;
  }

  void devJumpToLevel(int level) {
    startLevel(level);
    state_ = GameState::Playing;
    addMoney(static_cast<float>(static_cast<int>(tuning_.sheepPrice)));
    buySheep(1);
  }

  // Spawns config_.wolves wolves (max(0, level - 2)) into the registry.
  void spawnWolves();

  entt::registry& registry() { return registry_; }
  const entt::registry& registry() const { return registry_; }

 private:
  void flee(float dt);
  void flock(float dt);
  void graze(float dt);
  void resolveMerges();
  void updatePlayerMarker();

  void pushSound(SoundId id, int tier = 1, float pan = 0.0f) {
    pendingSounds_.push_back(SoundEvent{id, tier, pan});
  }

  std::vector<SoundEvent> pendingSounds_;
  float baaTimer_{0.0f};
  float grazeSoundTimer_{0.0f};

  GameState state_{GameState::Playing};
  float introTimer_{0.0f};
  bool hadSheep_{false};

  FlockCounts flockByTier_{};
  entt::registry registry_;
  Pasture pasture_{};
  Position cursor_{};
  LevelConfig config_{};
  TuningConfig tuning_{};
  UpgradeState upgrades_{};
  float money_{kStartingMoney};
  float lastPayout_{0.0f};
  int level_{1};
};

}  // namespace sim
