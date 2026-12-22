#pragma once

#include <entt/entt.hpp>

#include "sim/components.hpp"

namespace sim {

struct Pasture;

struct Sheepdog {
  float speed{4.5f};
};

inline constexpr float kWolfHuntCooldown = 30.0f;
inline constexpr float kWolfCatchRadius = 0.6f;

// Creates `count` wolves spread along the +x edge of the field.
void spawnWolfEntities(entt::registry& registry, int count);

// Decrements each wolf's hunting cooldown by dt seconds (clamped at zero).
void tickWolfCooldowns(entt::registry& registry, float dt);

// Nearest sheep to `from`, or entt::null when the flock is empty.
entt::entity findNearestSheep(const entt::registry& registry, const Position& from);

// Moves wolves that are not on cooldown toward their nearest sheep.
void chaseNearestSheep(entt::registry& registry, float dt);

// Destroys a sheep within kWolfCatchRadius and starts the wolf's cooldown.
void resolveWolfCatches(entt::registry& registry);

 // Runs cooldown tick, chase and catch resolution in order.
void updateWolves(entt::registry& registry, float dt);

// Creates `count` sheepdogs on a repeating grid inside the arena.
void spawnSheepdogEntities(entt::registry& registry, int count);

// Herds sheep toward grass, prioritising the sheep farthest from its target.
void updateSheepdogs(entt::registry& registry, const Pasture& pasture, float dt);

}  // namespace sim
