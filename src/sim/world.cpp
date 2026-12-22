#include "sim/world.hpp"

#include <algorithm>
#include <vector>

#include "sim/arena.hpp"
#include "sim/boids.hpp"
#include "sim/components.hpp"
#include "sim/flock_inventory.hpp"
#include "sim/steering.hpp"
#include "sim/wolf_ai.hpp"

namespace sim {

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
  for (entt::entity e : registry_.view<Sheep, Position>()) {
    const auto& s = registry_.get<Sheep>(e);
    const auto& p = registry_.get<Position>(e);
    pasture_.graze(p.x, p.z, s.grazeSpeed * tuning_.grazeSpeedScale * dt);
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
  registry_.ctx().insert_or_assign(TuningConfig{tuning_});
  updatePlayerMarker();
  flee(dt);
  applyGrassSeek(registry_, pasture_, cursor_, dt);
  flock(dt);
  registry_.ctx().insert_or_assign(FlockLedger{&flockByTier_});
  updateWolves(registry_, dt);
  clampActorsToArena(registry_);
  graze(dt);
  resolveMerges();

  // Pay out once, then pause until the player confirms the next level.
  if (levelComplete()) {
    lastPayout_ = tuning_.payoutPerLevel * level_ * level_;
    addMoney(lastPayout_);
    state_ = GameState::LevelComplete;
    return;
  }

  if (sheepCount() > 0) {
    hadSheep_ = true;
  } else if (hadSheep_) {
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
