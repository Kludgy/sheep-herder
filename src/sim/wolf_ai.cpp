#include "sim/wolf_ai.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

#include "sim/flock_inventory.hpp"
#include "sim/pasture.hpp"
#include "sim/tuning.hpp"

namespace sim {

void spawnWolfEntities(entt::registry& registry, int count) {
  // Wolves enter on a grid anchored at (9, 9) stepping -1.5 units, so every
  // spawn point stays inside the [-10, 10] arena for any realistic wolf count.
  for (int i = 0; i < count; ++i) {
    const auto e = registry.create();
    registry.emplace<Wolf>(e);
    registry.emplace<Position>(
        e, Position{9.0f - 1.5f * static_cast<float>(i % 12),
                    9.0f - 1.5f * static_cast<float>(i / 12)});
    registry.emplace<Velocity>(e);
  }
}

void spawnSheepdogEntities(entt::registry& registry, int count) {
  // Repeat the 12x12 spawn grid so every dog remains inside the arena.
  for (int i = 0; i < count; ++i) {
    const auto e = registry.create();
    registry.emplace<Sheepdog>(e);
    registry.emplace<Position>(
        e, Position{-9.0f + 1.5f * static_cast<float>(i % 12),
                    -9.0f + 1.5f * static_cast<float>((i / 12) % 12)});
    registry.emplace<Velocity>(e);
  }
}

void tickWolfCooldowns(entt::registry& registry, float dt) {
  for (entt::entity e : registry.view<Wolf>()) {
    auto& wolf = registry.get<Wolf>(e);
    wolf.cooldown = std::max(0.0f, wolf.cooldown - dt);
  }
}

entt::entity findNearestSheep(const entt::registry& registry, const Position& from) {
  entt::entity best{entt::null};
  float bestDistSq = std::numeric_limits<float>::max();
  for (entt::entity e : registry.view<Sheep>()) {
    const auto& p = registry.get<Position>(e);
    const float dx = p.x - from.x;
    const float dz = p.z - from.z;
    const float distSq = dx * dx + dz * dz;
    if (distSq < bestDistSq) {
      bestDistSq = distSq;
      best = e;
    }
  }
  return best;
}

void chaseNearestSheep(entt::registry& registry, float dt) {
  const TuningConfig t = tuningFrom(registry);

  for (auto [e, wolf, pos] : registry.view<Wolf, Position>().each()) {
    if (wolf.cooldown > 0.0f) continue;

    const entt::entity target = findNearestSheep(registry, pos);
    if (target == entt::null) continue;

    const auto& tp = registry.get<Position>(target);
    const float dx = tp.x - pos.x;
    const float dz = tp.z - pos.z;
    const float dist = std::sqrt(dx * dx + dz * dz);
    if (dist <= 0.0f) continue;

    const float step = std::min(wolf.speed * t.wolfSpeedScale * dt, dist);
    pos.x += dx / dist * step;
    pos.z += dz / dist * step;
  }
}

void resolveWolfCatches(entt::registry& registry) {
  // Snapshot the wolves first: destroying a sheep must not invalidate an
  // in-flight view iteration.
  std::vector<entt::entity> wolves;
  for (const auto [e, wolf, pos] : registry.view<Wolf, Position>().each()) {
    (void)wolf;
    (void)pos;
    wolves.push_back(e);
  }

  const TuningConfig t = tuningFrom(registry);
  const float catchDistSq = t.wolfCatchRadius * t.wolfCatchRadius;

  for (entt::entity w : wolves) {
    if (registry.get<Wolf>(w).cooldown > 0.0f) continue;

    const entt::entity target = findNearestSheep(registry, registry.get<Position>(w));
    if (target == entt::null) break;

    const auto& tp = registry.get<Position>(target);
    const auto& wp = registry.get<Position>(w);
    const float dx = tp.x - wp.x;
    const float dz = tp.z - wp.z;

    if (dx * dx + dz * dz <= catchDistSq) {
      if (auto* ledger = registry.ctx().find<FlockLedger>();
          ledger && ledger->counts) {
        const int tier = registry.get<Sheep>(target).tier;
        if ((*ledger->counts)[tier] > 0) {
          --(*ledger->counts)[tier];
        }
      }
      registry.destroy(target);
      registry.get<Wolf>(w).cooldown = t.wolfCooldown;
    }
  }
}

void updateSheepdogs(entt::registry& registry, const Pasture& pasture, float dt) {
  if (dt <= 0.0f) return;

  // Select the sheep whose nearest suitable grass tile is farthest away.
  entt::entity targetSheep{entt::null};
  Position grassTarget{};
  float farthestDistSq = -1.0f;
  for (entt::entity e : registry.view<Sheep, Position>()) {
    const auto& sheepPos = registry.get<Position>(e);
    Position candidateGrass{};
    if (!findNearestGrass(pasture, sheepPos, kGrassSeekMinAmount, candidateGrass)) {
      continue;
    }

    const float dx = candidateGrass.x - sheepPos.x;
    const float dz = candidateGrass.z - sheepPos.z;
    const float distSq = dx * dx + dz * dz;
    if (distSq > farthestDistSq) {
      farthestDistSq = distSq;
      targetSheep = e;
      grassTarget = candidateGrass;
    }
  }

  if (targetSheep == entt::null) return;

  constexpr float kHerdRadius = 3.0f;
  constexpr float kHerdRadiusSq = kHerdRadius * kHerdRadius;
  for (entt::entity e : registry.view<Sheepdog, Position>()) {
    const auto& dog = registry.get<Sheepdog>(e);
    auto& dogPos = registry.get<Position>(e);
    const auto& targetPos = registry.get<Position>(targetSheep);
    const float speed = std::max(0.0f, dog.speed);

    const float targetDx = targetPos.x - dogPos.x;
    const float targetDz = targetPos.z - dogPos.z;
    const float targetDist = std::sqrt(targetDx * targetDx + targetDz * targetDz);
    if (targetDist > 0.0f) {
      const float step = std::min(speed * dt, targetDist);
      dogPos.x += targetDx / targetDist * step;
      dogPos.z += targetDz / targetDist * step;
    }

    // Nearby sheep receive a velocity nudge toward the selected grass tile.
    for (entt::entity sheep : registry.view<Sheep, Position, Velocity>()) {
      auto& sheepPos = registry.get<Position>(sheep);
      const float dogDx = sheepPos.x - dogPos.x;
      const float dogDz = sheepPos.z - dogPos.z;
      if (dogDx * dogDx + dogDz * dogDz > kHerdRadiusSq) continue;

      const float grassDx = grassTarget.x - sheepPos.x;
      const float grassDz = grassTarget.z - sheepPos.z;
      const float grassDist = std::sqrt(grassDx * grassDx + grassDz * grassDz);
      if (grassDist <= 0.0f) continue;

      auto& vel = registry.get<Velocity>(sheep);
      const float nudge = speed * dt;
      vel.x += grassDx / grassDist * nudge;
      vel.z += grassDz / grassDist * nudge;
    }
  }
}

void updateWolves(entt::registry& registry, float dt) {
  tickWolfCooldowns(registry, dt);
  chaseNearestSheep(registry, dt);
  resolveWolfCatches(registry);
}

}  // namespace sim
