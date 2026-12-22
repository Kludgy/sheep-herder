#pragma once

#include <algorithm>

#include <entt/entt.hpp>

#include "sim/game_state.hpp"
#include "sim/steering.hpp"
#include "sim/wolf_ai.hpp"

namespace sim {

struct TuningConfig {
  float separationRadius{1.5f};
  float alignmentRadius{3.0f};
  float cohesionRadius{4.0f};
  float separationWeight{2.0f};
  float alignmentWeight{1.0f};
  float cohesionWeight{1.0f};
  float fleeRadius{5.0f};
  float fleeWeight{3.0f};
  float grassSeekWeight{kGrassSeekWeight};
  float grassArriveRadius{kGrassArriveRadius};
  float steeringFleeRadius{kSteeringFleeRadius};
  float grassSeekMinAmount{kGrassSeekMinAmount};
  float wolfSpeedScale{1.0f};
  float wolfCooldown{kWolfHuntCooldown};
  float wolfCatchRadius{kWolfCatchRadius};
  float startingMoney{10.0f};
  float sheepPrice{5.0f};
  float payoutPerLevel{10.0f};
  float mergeThreshold{10.0f};
  float grazeSpeedScale{1.0f};
  float levelIntroSeconds{kLevelIntroSeconds};
};

enum class TuningKey : int {
  SeparationRadius,
  AlignmentRadius,
  CohesionRadius,
  SeparationWeight,
  AlignmentWeight,
  CohesionWeight,
  FleeRadius,
  FleeWeight,
  GrassSeekWeight,
  GrassArriveRadius,
  SteeringFleeRadius,
  GrassSeekMinAmount,
  WolfSpeedScale,
  WolfCooldown,
  WolfCatchRadius,
  StartingMoney,
  SheepPrice,
  PayoutPerLevel,
  MergeThreshold,
  GrazeSpeedScale,
  LevelIntroSeconds,
  Count
};

inline void setTuning(TuningConfig& t, TuningKey key, float v) {
  switch (key) {
    case TuningKey::SeparationRadius:
      t.separationRadius = std::max(0.0f, v);
      break;
    case TuningKey::AlignmentRadius:
      t.alignmentRadius = std::max(0.0f, v);
      break;
    case TuningKey::CohesionRadius:
      t.cohesionRadius = std::max(0.0f, v);
      break;
    case TuningKey::SeparationWeight:
      t.separationWeight = std::max(0.0f, v);
      break;
    case TuningKey::AlignmentWeight:
      t.alignmentWeight = std::max(0.0f, v);
      break;
    case TuningKey::CohesionWeight:
      t.cohesionWeight = std::max(0.0f, v);
      break;
    case TuningKey::FleeRadius:
      t.fleeRadius = std::max(0.0f, v);
      break;
    case TuningKey::FleeWeight:
      t.fleeWeight = std::max(0.0f, v);
      break;
    case TuningKey::GrassSeekWeight:
      t.grassSeekWeight = std::max(0.0f, v);
      break;
    case TuningKey::GrassArriveRadius:
      t.grassArriveRadius = std::max(0.0f, v);
      break;
    case TuningKey::SteeringFleeRadius:
      t.steeringFleeRadius = std::max(0.0f, v);
      break;
    case TuningKey::GrassSeekMinAmount:
      t.grassSeekMinAmount = std::max(0.0f, v);
      break;
    case TuningKey::WolfSpeedScale:
      t.wolfSpeedScale = std::max(0.0f, v);
      break;
    case TuningKey::WolfCooldown:
      t.wolfCooldown = std::max(0.0f, v);
      break;
    case TuningKey::WolfCatchRadius:
      t.wolfCatchRadius = std::max(0.0f, v);
      break;
    case TuningKey::StartingMoney:
      t.startingMoney = std::max(0.0f, v);
      break;
    case TuningKey::SheepPrice:
      t.sheepPrice = std::max(1.0f, v);
      break;
    case TuningKey::PayoutPerLevel:
      t.payoutPerLevel = std::max(0.0f, v);
      break;
    case TuningKey::MergeThreshold:
      t.mergeThreshold = std::max(2.0f, v);
      break;
    case TuningKey::GrazeSpeedScale:
      t.grazeSpeedScale = std::max(0.0f, v);
      break;
    case TuningKey::LevelIntroSeconds:
      t.levelIntroSeconds = std::max(0.0f, v);
      break;
    case TuningKey::Count:
      break;
  }
}

inline TuningConfig tuningFrom(const entt::registry& r) {
  if (const auto* tuning = r.ctx().find<TuningConfig>()) {
    return *tuning;
  }
  return TuningConfig{};
}

}  // namespace sim
