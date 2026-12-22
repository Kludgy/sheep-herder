#pragma once

#include <cmath>
#include <vector>

#include <entt/entt.hpp>

#include "sim/components.hpp"
#include "sim/tuning.hpp"

namespace sim {

inline void applyFlee(entt::registry& registry) {
  const TuningConfig t = tuningFrom(registry);

  entt::entity cursor{entt::null};
  for (auto e : registry.view<const Player>()) {
    cursor = e;
    break;
  }
  if (cursor == entt::null) return;

  const auto& cursorPos = registry.get<Position>(cursor);

  for (entt::entity e : registry.view<Sheep, Position, Velocity>()) {
    const auto& pos = registry.get<Position>(e);
    const float dx = pos.x - cursorPos.x;
    const float dz = pos.z - cursorPos.z;
    const float distSq = dx * dx + dz * dz;

    if (distSq > 0.0f && distSq < t.fleeRadius * t.fleeRadius) {
      auto& vel = registry.get<Velocity>(e);
      const float invDist = 1.0f / std::sqrt(distSq);
      vel.x += t.fleeWeight * dx * invDist * invDist;
      vel.z += t.fleeWeight * dz * invDist * invDist;
    }
  }
}

inline void applyFlock(entt::registry& registry, float dt) {
  const TuningConfig t = tuningFrom(registry);

  std::vector<entt::entity> sheepEntities;
  for (entt::entity e : registry.view<Sheep, Position, Velocity>()) {
    sheepEntities.push_back(e);
  }

  if (sheepEntities.empty()) return;

  for (entt::entity e : sheepEntities) {
    const auto& pos = registry.get<Position>(e);
    auto& vel = registry.get<Velocity>(e);

    float separationX{0.0f}, separationZ{0.0f};
    int separationCount{0};
    float alignmentVx{0.0f}, alignmentVz{0.0f};
    int alignmentCount{0};
    float cohesionCenterX{0.0f}, cohesionCenterZ{0.0f};
    int cohesionCount{0};

    for (entt::entity other : sheepEntities) {
      if (other == e) continue;

      const auto& otherPos = registry.get<Position>(other);
      const auto& otherVel = registry.get<Velocity>(other);

      const float dx = pos.x - otherPos.x;
      const float dz = pos.z - otherPos.z;
      const float distSq = dx * dx + dz * dz;

      if (distSq > 0.0f && distSq < t.separationRadius * t.separationRadius) {
        separationX += dx / distSq;
        separationZ += dz / distSq;
        ++separationCount;
      }

      if (distSq < t.alignmentRadius * t.alignmentRadius) {
        alignmentVx += otherVel.x;
        alignmentVz += otherVel.z;
        ++alignmentCount;
      }

      if (distSq < t.cohesionRadius * t.cohesionRadius) {
        cohesionCenterX += otherPos.x;
        cohesionCenterZ += otherPos.z;
        ++cohesionCount;
      }
    }

    if (separationCount > 0) {
      vel.x += t.separationWeight * separationX / static_cast<float>(separationCount);
      vel.z += t.separationWeight * separationZ / static_cast<float>(separationCount);
    }

    if (alignmentCount > 0) {
      const float avgVx = alignmentVx / static_cast<float>(alignmentCount);
      const float avgVz = alignmentVz / static_cast<float>(alignmentCount);
      vel.x += t.alignmentWeight * (avgVx - vel.x);
      vel.z += t.alignmentWeight * (avgVz - vel.z);
    }

    if (cohesionCount > 0) {
      const float centerX = cohesionCenterX / static_cast<float>(cohesionCount);
      const float centerZ = cohesionCenterZ / static_cast<float>(cohesionCount);
      vel.x += t.cohesionWeight * (centerX - pos.x);
      vel.z += t.cohesionWeight * (centerZ - pos.z);
    }

    const float damping = std::pow(t.velocityDamping, dt * 60.0f);
    vel.x *= damping;
    vel.z *= damping;

    auto& updatedPos = registry.get<Position>(e);
    updatedPos.x += vel.x * dt;
    updatedPos.z += vel.z * dt;
  }
}

}  // namespace sim
