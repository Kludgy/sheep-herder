#pragma once

#include <cmath>
#include <vector>

#include <entt/entt.hpp>

#include "sim/components.hpp"

namespace sim {

inline void applyFlee(entt::registry& registry) {
  constexpr float kFleeRadius = 5.0f;
  constexpr float kFleeWeight = 3.0f;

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

    if (distSq > 0.0f && distSq < kFleeRadius * kFleeRadius) {
      auto& vel = registry.get<Velocity>(e);
      const float invDist = 1.0f / std::sqrt(distSq);
      vel.x += kFleeWeight * dx * invDist * invDist;
      vel.z += kFleeWeight * dz * invDist * invDist;
    }
  }
}

inline void applyFlock(entt::registry& registry, float dt) {
  constexpr float kSeparationRadius = 1.5f;
  constexpr float kAlignmentRadius = 3.0f;
  constexpr float kCohesionRadius = 4.0f;
  constexpr float kSeparationWeight = 2.0f;
  constexpr float kAlignmentWeight = 1.0f;
  constexpr float kCohesionWeight = 1.0f;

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

      if (distSq > 0.0f && distSq < kSeparationRadius * kSeparationRadius) {
        separationX += dx / distSq;
        separationZ += dz / distSq;
        ++separationCount;
      }

      if (distSq < kAlignmentRadius * kAlignmentRadius) {
        alignmentVx += otherVel.x;
        alignmentVz += otherVel.z;
        ++alignmentCount;
      }

      if (distSq < kCohesionRadius * kCohesionRadius) {
        cohesionCenterX += otherPos.x;
        cohesionCenterZ += otherPos.z;
        ++cohesionCount;
      }
    }

    if (separationCount > 0) {
      vel.x += kSeparationWeight * separationX / static_cast<float>(separationCount);
      vel.z += kSeparationWeight * separationZ / static_cast<float>(separationCount);
    }

    if (alignmentCount > 0) {
      const float avgVx = alignmentVx / static_cast<float>(alignmentCount);
      const float avgVz = alignmentVz / static_cast<float>(alignmentCount);
      vel.x += kAlignmentWeight * (avgVx - vel.x);
      vel.z += kAlignmentWeight * (avgVz - vel.z);
    }

    if (cohesionCount > 0) {
      const float centerX = cohesionCenterX / static_cast<float>(cohesionCount);
      const float centerZ = cohesionCenterZ / static_cast<float>(cohesionCount);
      vel.x += kCohesionWeight * (centerX - pos.x);
      vel.z += kCohesionWeight * (centerZ - pos.z);
    }

    auto& updatedPos = registry.get<Position>(e);
    updatedPos.x += vel.x * dt;
    updatedPos.z += vel.z * dt;
  }
}

}  // namespace sim
