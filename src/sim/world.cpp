#include "sim/world.hpp"

#include <algorithm>
#include <vector>

#include "sim/arena.hpp"
#include "sim/boids.hpp"
#include "sim/components.hpp"
#include "sim/flock_inventory.hpp"
#include "sim/steering.hpp"
#include "sim/upgrades.hpp"
#include "sim/wolf_ai.hpp"

namespace sim {

bool findBestGrassPatch(const Pasture& pasture, const Position& from, float minAmount,
                        Position& outCenter);

namespace {

constexpr float kBaaInterval = 4.0f;
constexpr float kGrazeSoundInterval = 0.5f;
constexpr float kWolfGrowlInterval = 6.0f;

// Per-world timer stored alongside the registry's other context state.
struct WolfGrowlTimer {
  float remaining{0.0f};
};

}  // namespace

void World::startLevel(int level) {
  hadSheep_ = false;

  // Clear every actor, then recreate the persistent flock below.
  registry_.clear();

  level_ = std::max(1, level);
  config_.level = level_;
  config_.wolves = std::max(0, level_ - 2);
  config_.payout = 10.0f * static_cast<float>(level_);
  pasture_.reset(static_cast<float>(level_));
  spawnWolves();
  spawnFlock(registry_, flockByTier_);
  spawnSheepdogEntities(registry_, upgrades_.sheepdogLevel);
}

void World::addMoney(float amount) { money_ += amount; }

void World::spawnWolves() {
  spawnWolfEntities(registry_, config_.wolves);
}

bool World::canBuySheep() const {
  return money_ >= static_cast<int>(tuning_.sheepPrice);
}

void World::buySheep(int tier) {
  if (tier < 1 || tier > kMaxSheepTier || !canBuySheep()) return;
  money_ -= static_cast<int>(tuning_.sheepPrice);
  spawnSheepEntity(registry_, tier, Position{});
  ++flockByTier_[tier];
  pushSound(SoundId::BuySheep, tier);
}

std::size_t World::sheepCount() const {
  return registry_.view<const Sheep>().size();
}

std::size_t World::sheepCountOfTier(int tier) const {
  std::size_t n = 0;
  for (entt::entity e : registry_.view<Sheep>()) {
    if (registry_.get<Sheep>(e).tier == tier) ++n;
  }
  return n;
}

std::size_t World::wolfCount() const {
  return registry_.view<const Wolf>().size();
}

void World::graze(float dt) {
  const float grazeScale = tuning_.grazeSpeedScale * yieldMultiplier(upgrades_);
  constexpr float kTargetRadius = kPastureTileSize * 0.85f;
  constexpr float kTargetRadiusSq = kTargetRadius * kTargetRadius;

  for (entt::entity e : registry_.view<Sheep, Position>()) {
    auto& s = registry_.get<Sheep>(e);
    const auto& p = registry_.get<Position>(e);
    s.targetLockTimer -= dt;

    bool hasTarget = s.targetLockTimer > 0.0f && s.targetTileX >= 0 &&
                     s.targetTileX < kPastureTiles && s.targetTileZ >= 0 &&
                     s.targetTileZ < kPastureTiles;
    if (hasTarget) {
      hasTarget = pasture_.tileAmount(s.targetTileX, s.targetTileZ) > 0.001f;
    }

    if (!hasTarget) {
      Position target{};
      if (!findBestGrassPatch(pasture_, p, 0.001f, target)) {
        s.targetTileX = -1;
        s.targetTileZ = -1;
        s.targetLockTimer = 0.0f;
        continue;
      }
      s.targetTileX = Pasture::tileCoord(target.x);
      s.targetTileZ = Pasture::tileCoord(target.z);
      s.targetLockTimer = tuning_.grassLockSeconds;
    }

    const Position center = tileCenter(s.targetTileX, s.targetTileZ);
    const float dx = center.x - p.x;
    const float dz = center.z - p.z;
    if (dx * dx + dz * dz > kTargetRadiusSq) continue;

    pasture_.graze(center.x, center.z, s.grazeSpeed * grazeScale * dt);
  }
}

void World::resolveMerges() {
  const int mergeThreshold = static_cast<int>(tuning_.mergeThreshold);

  // Collapse the configured number of tier-N sheep into one tier-(N+1) sheep.
  for (int tier = 1; tier < kMaxSheepTier; ++tier) {
    while (sheepCountOfTier(tier) >= static_cast<std::size_t>(mergeThreshold)) {
      // Collect victims first: destroying entities straight out of a view
      // invalidates the iteration and skips sheep.
      std::vector<entt::entity> victims;
      victims.reserve(static_cast<std::size_t>(mergeThreshold));
      for (entt::entity e : registry_.view<Sheep>()) {
        if (registry_.get<Sheep>(e).tier == tier) {
          victims.push_back(e);
          if (victims.size() == static_cast<std::size_t>(mergeThreshold)) break;
        }
      }
      if (victims.size() != static_cast<std::size_t>(mergeThreshold)) break;

      for (entt::entity e : victims) registry_.destroy(e);
      flockByTier_[tier] =
          std::max(0, flockByTier_[tier] - mergeThreshold);

      spawnSheepEntity(registry_, tier + 1, Position{});
      ++flockByTier_[tier + 1];
      pushSound(SoundId::MergeSheep, tier + 1);
    }
  }
}

void World::setCursor(float x, float z) { cursor_ = Position{x, z}; }

void World::updatePlayerMarker() {
  // Ensure exactly one Player-tagged entity exists and keep it at the cursor.
  entt::entity player{entt::null};
  for (auto e : registry_.view<const Player>()) {
    if (player == entt::null) {
      player = e;
    } else {
      registry_.destroy(e);
    }
  }

  if (player == entt::null) {
    player = registry_.create();
    registry_.emplace<Player>(player);
    registry_.emplace<Position>(player);
  }

  auto& pos = registry_.get<Position>(player);
  pos.x = cursor_.x;
  pos.z = cursor_.z;
}

void World::update(float dt) {
  if (dt <= 0.0f) return;
  if (state_ == GameState::LevelIntro) {
    introTimer_ -= dt;
    if (introTimer_ <= 0.0f) state_ = GameState::Playing;
    return;
  }
  if (state_ != GameState::Playing) return;
  TuningConfig effectiveTuning = tuning_;
  effectiveTuning.fleeRadius += whistleRadiusBonus(upgrades_);
  registry_.ctx().insert_or_assign(effectiveTuning);
  updatePlayerMarker();
  flee(dt);
  applyGrassSeek(registry_, pasture_, cursor_, dt);
  updateSheepdogs(registry_, pasture_, dt);
  flock(dt);
  registry_.ctx().insert_or_assign(FlockLedger{&flockByTier_});
  const std::size_t sheepBeforeWolves = sheepCount();
  updateWolves(registry_, dt);
  if (sheepCount() < sheepBeforeWolves) {
    pushSound(SoundId::WolfCatch);
  }
  clampActorsToArena(registry_);

  const float grassBeforeGraze = pasture_.totalUnits();
  graze(dt);
  const bool grazed = pasture_.totalUnits() < grassBeforeGraze;
  resolveMerges();

  if (sheepCount() > 0) {
    baaTimer_ -= dt;
    if (baaTimer_ <= 0.0f) {
      int highestTier = 1;
      for (int tier = kMaxSheepTier; tier >= 1; --tier) {
        if (sheepCountOfTier(tier) > 0) {
          highestTier = tier;
          break;
        }
      }
      pushSound(SoundId::SheepBaa, highestTier);
      baaTimer_ = kBaaInterval;
    }
  } else {
    baaTimer_ = 0.0f;
  }

  grazeSoundTimer_ -= dt;
  if (grazed && grazeSoundTimer_ <= 0.0f) {
    pushSound(SoundId::GrazeTick);
    grazeSoundTimer_ = kGrazeSoundInterval;
  }

  WolfGrowlTimer growlTimer{};
  if (const auto* current = registry_.ctx().find<WolfGrowlTimer>()) {
    growlTimer = *current;
  }
  if (wolfCount() > 0) {
    growlTimer.remaining -= dt;
    if (growlTimer.remaining <= 0.0f) {
      pushSound(SoundId::WolfGrowl);
      growlTimer.remaining = kWolfGrowlInterval;
    }
  } else {
    growlTimer.remaining = 0.0f;
  }
  registry_.ctx().insert_or_assign(growlTimer);

  // Pay out once, then pause until the player confirms the next level.
  if (levelComplete()) {
    lastPayout_ = tuning_.payoutPerLevel * level_ * level_;
    addMoney(lastPayout_);
    pushSound(SoundId::LevelComplete);
    state_ = GameState::LevelComplete;
    return;
  }

  if (sheepCount() > 0) {
    hadSheep_ = true;
  } else if (hadSheep_) {
    pushSound(SoundId::GameOver);
    state_ = GameState::GameOver;
    return;
  }
}

void World::flock(float dt) { applyFlock(registry_, dt); }

void World::flee(float dt) {
  applyFlee(registry_);
  (void)dt;
}

}  // namespace sim
