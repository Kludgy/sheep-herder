#include "sim/wolf_ai.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

#include "sim/flock_inventory.hpp"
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

void updateWolves(entt::registry& registry, float dt) {
  tickWolfCooldowns(registry, dt);
  chaseNearestSheep(registry, dt);
  resolveWolfCatches(registry);
}

}  // namespace sim
