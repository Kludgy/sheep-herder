#pragma once

#include <algorithm>

#include <entt/entt.hpp>

#include "sim/game_state.hpp"
#include "sim/steering.hpp"
#include "sim/wolf_ai.hpp"

namespace sim {

struct TuningConfig {
  float separationRadius{1.354f};
  float alignmentRadius{0.163f};
  float cohesionRadius{0.341f};
  float separationWeight{0.045f};
  float alignmentWeight{0.268f};
  float cohesionWeight{0.106f};
  float fleeRadius{5.000f};
  float fleeWeight{0.276f};
  float grassSeekWeight{1.165f};
  float grassArriveRadius{0.300f};
  float steeringFleeRadius{5.000f};
  float grassSeekMinAmount{0.100f};
  float wolfSpeedScale{1.000f};
  float wolfCooldown{2.000f};
  float wolfCatchRadius{0.600f};
  float startingMoney{10.000f};
  float sheepPrice{5.000f};
  float payoutPerLevel{10.000f};
  float mergeThreshold{10.000f};
  float grazeSpeedScale{1.000f};
  float levelIntroSeconds{2.000f};
  float velocityDamping{0.92f};
  float grassLockSeconds{2.5f};
  float whistleBonusPerLevel{0.75f};
  float yieldBonusPerLevel{0.25f};
  float sheepdogSpeed{4.5f};
  float sfxMasterVolume{0.65f};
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
  VelocityDamping,
  GrassLockSeconds,
  WhistleBonusPerLevel,
  YieldBonusPerLevel,
  SheepdogSpeed,
  SfxMasterVolume,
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
    case TuningKey::VelocityDamping:
      t.velocityDamping = std::clamp(v, 0.0f, 1.0f);
      break;
    case TuningKey::GrassLockSeconds:
      t.grassLockSeconds = std::max(0.0f, v);
      break;
    case TuningKey::WhistleBonusPerLevel:
      t.whistleBonusPerLevel = std::max(0.0f, v);
      break;
    case TuningKey::YieldBonusPerLevel:
      t.yieldBonusPerLevel = std::max(0.0f, v);
      break;
    case TuningKey::SheepdogSpeed:
      t.sheepdogSpeed = std::max(0.0f, v);
      break;
    case TuningKey::SfxMasterVolume:
      t.sfxMasterVolume = std::clamp(v, 0.0f, 1.0f);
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
