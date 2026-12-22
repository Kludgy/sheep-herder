#include "sim/world.hpp"

#include <algorithm>
#include <vector>

#include "sim/arena.hpp"
#include "sim/components.hpp"
#include "sim/steering.hpp"
#include "sim/wolf_ai.hpp"

namespace sim {
namespace {

constexpr int kMergeThreshold = 10;
constexpr float kBaseGrazeSpeed = 1.0f;

float grazeSpeedForTier(int tier) {
  // Tier N grazes at 2^(N-1); clamp to keep the shift well defined.
  const int t = std::clamp(tier, 1, 24);
  return kBaseGrazeSpeed * static_cast<float>(1u << (t - 1));
}

}  // namespace

void World::startLevel(int level) {
  hadSheep_ = false;

  // A level starts from a clean slate: drop every sheep and wolf.
  registry_.destroy(registry_.storage<entt::entity>().begin(),
                    registry_.storage<entt::entity>().end());

  level_ = std::max(1, level);
  config_.level = level_;
  config_.wolves = std::max(0, level_ - 2);
  config_.payout = 10.0f * static_cast<float>(level_);
  pasture_.reset(static_cast<float>(level_));
  money_ = 50.0f;  // Starting capital so the player can buy sheep.
  spawnWolves();
}

void World::addMoney(float amount) { money_ += amount; }

void World::spawnWolves() {
  spawnWolfEntities(registry_, config_.wolves);
}

bool World::canBuySheep() const {
  return money_ >= static_cast<float>(config_.sheepPrice);
}

void World::buySheep(int tier) {
  if (tier < 1 || !canBuySheep()) return;
  money_ -= static_cast<float>(config_.sheepPrice);
  const auto e = registry_.create();
  registry_.emplace<Sheep>(e, Sheep{tier, grazeSpeedForTier(tier)});
  registry_.emplace<Position>(e);
  registry_.emplace<Velocity>(e);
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
    pasture_.graze(p.x, p.z, s.grazeSpeed * dt);
  }
}

void World::resolveMerges() {
  // Collapse 10 sheep of tier N into 1 sheep of tier N+1, repeatedly.
  for (int tier = 1; tier < 24; ++tier) {
    while (sheepCountOfTier(tier) >= kMergeThreshold) {
      // Collect victims first: destroying entities straight out of a view
      // invalidates the iteration and skips sheep.
      std::vector<entt::entity> victims;
      victims.reserve(kMergeThreshold);
      for (entt::entity e : registry_.view<Sheep>()) {
        if (registry_.get<Sheep>(e).tier == tier) {
          victims.push_back(e);
          if (victims.size() == static_cast<std::size_t>(kMergeThreshold)) break;
        }
      }
      if (victims.size() != static_cast<std::size_t>(kMergeThreshold)) break;

      for (entt::entity e : victims) registry_.destroy(e);

      const auto survivor = registry_.create();
      registry_.emplace<Sheep>(survivor,
                               Sheep{tier + 1, grazeSpeedForTier(tier + 1)});
      registry_.emplace<Position>(survivor);
      registry_.emplace<Velocity>(survivor);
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
  updatePlayerMarker();
  flee(dt);
  applyGrassSeek(registry_, pasture_, cursor_, dt);
  flock(dt);
  updateWolves(registry_, dt);
  clampActorsToArena(registry_);
  graze(dt);
  resolveMerges();

  // Pay out once, then pause until the player confirms the next level.
  if (levelComplete()) {
    addMoney(config_.payout * static_cast<float>(level_));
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

void World::flock(float dt) {
  // Boids algorithm: separation, alignment, cohesion for sheep entities.
  constexpr float kSeparationRadius = 1.5f;
  constexpr float kAlignmentRadius = 3.0f;
  constexpr float kCohesionRadius = 4.0f;
  constexpr float kSeparationWeight = 2.0f;
  constexpr float kAlignmentWeight = 1.0f;
  constexpr float kCohesionWeight = 1.0f;

  // Collect sheep positions and velocities for neighbor queries.
  std::vector<entt::entity> sheepEntities;
  for (entt::entity e : registry_.view<Sheep, Position, Velocity>()) {
    sheepEntities.push_back(e);
  }

  if (sheepEntities.empty()) return;

  // Compute steering forces for each sheep.
  for (entt::entity e : sheepEntities) {
    const auto& pos = registry_.get<Position>(e);
    const auto& vel = registry_.get<Velocity>(e);

    float separationX{0.0f}, separationZ{0.0f};
    int separationCount{0};
    float alignmentVx{0.0f}, alignmentVz{0.0f};
    int alignmentCount{0};
    float cohesionCenterX{0.0f}, cohesionCenterZ{0.0f};
    int cohesionCount{0};

    // Accumulate neighbor contributions within each radius.
    for (entt::entity other : sheepEntities) {
      if (other == e) continue;

      const auto& otherPos = registry_.get<Position>(other);
      const auto& otherVel = registry_.get<Velocity>(other);

      const float dx = pos.x - otherPos.x;
      const float dz = pos.z - otherPos.z;
      const float distSq = dx * dx + dz * dz;

      // Separation: steer away from close neighbors.
      if (distSq > 0.0f && distSq < kSeparationRadius * kSeparationRadius) {
        separationX += dx / distSq;
        separationZ += dz / distSq;
        ++separationCount;
      }

      // Alignment: match velocity of nearby sheep.
      if (distSq < kAlignmentRadius * kAlignmentRadius) {
        alignmentVx += otherVel.x;
        alignmentVz += otherVel.z;
        ++alignmentCount;
      }

      // Cohesion: steer toward center of mass of local flock.
      if (distSq < kCohesionRadius * kCohesionRadius) {
        cohesionCenterX += otherPos.x;
        cohesionCenterZ += otherPos.z;
        ++cohesionCount;
      }
    }

    // Apply separation force.
    auto& steer = registry_.get<Velocity>(e);
    if (separationCount > 0) {
      steer.x += kSeparationWeight * separationX / static_cast<float>(separationCount);
      steer.z += kSeparationWeight * separationZ / static_cast<float>(separationCount);
    }

    // Apply alignment force.
    if (alignmentCount > 0) {
      const float avgVx = alignmentVx / static_cast<float>(alignmentCount);
      const float avgVz = alignmentVz / static_cast<float>(alignmentCount);
      steer.x += kAlignmentWeight * (avgVx - vel.x);
      steer.z += kAlignmentWeight * (avgVz - vel.z);
    }

    // Apply cohesion force.
    if (cohesionCount > 0) {
      const float centerX = cohesionCenterX / static_cast<float>(cohesionCount);
      const float centerZ = cohesionCenterZ / static_cast<float>(cohesionCount);
      steer.x += kCohesionWeight * (centerX - pos.x);
      steer.z += kCohesionWeight * (centerZ - pos.z);
    }

    // Integrate position from velocity.
    auto& updatedPos = registry_.get<Position>(e);
    updatedPos.x += vel.x * dt;
    updatedPos.z += vel.z * dt;
  }
}

void World::flee(float dt) {
  // Steer sheep away from the player/cursor position.
  constexpr float kFleeRadius = 5.0f;
  constexpr float kFleeWeight = 3.0f;

  entt::entity cursor{entt::null};
  for (auto e : registry_.view<const Player>()) {
    cursor = e;
    break;
  }
  if (cursor == entt::null) return;

  const auto& cursorPos = registry_.get<Position>(cursor);

  for (entt::entity e : registry_.view<Sheep, Position, Velocity>()) {
    const auto& pos = registry_.get<Position>(e);
    float dx = pos.x - cursorPos.x;
    float dz = pos.z - cursorPos.z;
    const float distSq = dx * dx + dz * dz;

    if (distSq > 0.0f && distSq < kFleeRadius * kFleeRadius) {
      auto& vel = registry_.get<Velocity>(e);
      // Inverse-distance repulsion: stronger when closer.
      const float invDist = 1.0f / std::sqrt(distSq);
      vel.x += kFleeWeight * dx * invDist * invDist;
      vel.z += kFleeWeight * dz * invDist * invDist;
    }
  }

  (void)dt;  // Position integration is owned by flock().
}

}  // namespace sim
