#pragma once

#include <array>
#include <string_view>

#include "sim/tuning.hpp"
#include "sim/ui_contract.hpp"

namespace sim {

enum class PropertyType { Float, Button };

struct PropertyItem {
  std::string_view section;
  std::string_view label;
  PropertyType type{PropertyType::Float};
  int key{0};
  float min{0.0f};
  float max{0.0f};
};

inline constexpr auto kPropertyGrid = std::to_array<PropertyItem>({
    {"Flocking", "Separation Radius", PropertyType::Float,
     static_cast<int>(TuningKey::SeparationRadius), 0.0f, 5.0f},
    {"Flocking", "Alignment Radius", PropertyType::Float,
     static_cast<int>(TuningKey::AlignmentRadius), 0.0f, 5.0f},
    {"Flocking", "Cohesion Radius", PropertyType::Float,
     static_cast<int>(TuningKey::CohesionRadius), 0.0f, 5.0f},
    {"Flocking", "Separation Weight", PropertyType::Float,
     static_cast<int>(TuningKey::SeparationWeight), 0.0f, 2.0f},
    {"Flocking", "Alignment Weight", PropertyType::Float,
     static_cast<int>(TuningKey::AlignmentWeight), 0.0f, 2.0f},
    {"Flocking", "Cohesion Weight", PropertyType::Float,
     static_cast<int>(TuningKey::CohesionWeight), 0.0f, 2.0f},
    {"Fleeing", "Flee Radius", PropertyType::Float,
     static_cast<int>(TuningKey::FleeRadius), 0.0f, 20.0f},
    {"Fleeing", "Flee Weight", PropertyType::Float,
     static_cast<int>(TuningKey::FleeWeight), 0.0f, 5.0f},
    {"Grass Seeking", "Grass Seek Weight", PropertyType::Float,
     static_cast<int>(TuningKey::GrassSeekWeight), 0.0f, 5.0f},
    {"Grass Seeking", "Grass Arrive Radius", PropertyType::Float,
     static_cast<int>(TuningKey::GrassArriveRadius), 0.0f, 5.0f},
    {"Grass Seeking", "Steering Flee Radius", PropertyType::Float,
     static_cast<int>(TuningKey::SteeringFleeRadius), 0.0f, 20.0f},
    {"Grass Seeking", "Grass Seek Min Amount", PropertyType::Float,
     static_cast<int>(TuningKey::GrassSeekMinAmount), 0.0f, 1.0f},
    {"Wolves", "Wolf Speed Scale", PropertyType::Float,
     static_cast<int>(TuningKey::WolfSpeedScale), 0.0f, 5.0f},
    {"Wolves", "Wolf Cooldown", PropertyType::Float,
     static_cast<int>(TuningKey::WolfCooldown), 0.0f, 120.0f},
    {"Wolves", "Wolf Catch Radius", PropertyType::Float,
     static_cast<int>(TuningKey::WolfCatchRadius), 0.0f, 5.0f},
    {"Economy & Levels", "Starting Money", PropertyType::Float,
     static_cast<int>(TuningKey::StartingMoney), 0.0f, 1000.0f},
    {"Economy & Levels", "Sheep Price", PropertyType::Float,
     static_cast<int>(TuningKey::SheepPrice), 1.0f, 1000.0f},
    {"Economy & Levels", "Payout Per Level", PropertyType::Float,
     static_cast<int>(TuningKey::PayoutPerLevel), 0.0f, 1000.0f},
    {"Economy & Levels", "Merge Threshold", PropertyType::Float,
     static_cast<int>(TuningKey::MergeThreshold), 2.0f, 100.0f},
    {"Economy & Levels", "Graze Speed Scale", PropertyType::Float,
     static_cast<int>(TuningKey::GrazeSpeedScale), 0.0f, 10.0f},
    {"Economy & Levels", "Level Intro Seconds", PropertyType::Float,
     static_cast<int>(TuningKey::LevelIntroSeconds), 0.0f, 30.0f},
    {"Movement", "Velocity Damping", PropertyType::Float,
     static_cast<int>(TuningKey::VelocityDamping), 0.0f, 1.0f},
    {"Grazing", "Grass Lock Seconds", PropertyType::Float,
     static_cast<int>(TuningKey::GrassLockSeconds), 0.0f, 30.0f},
    {"Upgrades", "Whistle Bonus Per Level", PropertyType::Float,
     static_cast<int>(TuningKey::WhistleBonusPerLevel), 0.0f, 10.0f},
    {"Upgrades", "Yield Bonus Per Level", PropertyType::Float,
     static_cast<int>(TuningKey::YieldBonusPerLevel), 0.0f, 10.0f},
    {"Upgrades", "Sheepdog Speed", PropertyType::Float,
     static_cast<int>(TuningKey::SheepdogSpeed), 0.0f, 20.0f},
    {"Audio", "SFX Master Volume", PropertyType::Float,
     static_cast<int>(TuningKey::SfxMasterVolume), 0.0f, 1.0f},
    {"SFX Soundboard", "Buy Sheep", PropertyType::Button,
     static_cast<int>(SoundId::BuySheep), 0.0f, 0.0f},
    {"SFX Soundboard", "Merge Sheep", PropertyType::Button,
     static_cast<int>(SoundId::MergeSheep), 0.0f, 0.0f},
    {"SFX Soundboard", "Graze Tick", PropertyType::Button,
     static_cast<int>(SoundId::GrazeTick), 0.0f, 0.0f},
    {"SFX Soundboard", "Sheep Baa", PropertyType::Button,
     static_cast<int>(SoundId::SheepBaa), 0.0f, 0.0f},
    {"SFX Soundboard", "Wolf Growl", PropertyType::Button,
     static_cast<int>(SoundId::WolfGrowl), 0.0f, 0.0f},
    {"SFX Soundboard", "Wolf Catch", PropertyType::Button,
     static_cast<int>(SoundId::WolfCatch), 0.0f, 0.0f},
    {"SFX Soundboard", "Level Complete", PropertyType::Button,
     static_cast<int>(SoundId::LevelComplete), 0.0f, 0.0f},
    {"SFX Soundboard", "Game Over", PropertyType::Button,
     static_cast<int>(SoundId::GameOver), 0.0f, 0.0f},
    {"SFX Soundboard", "Buy Upgrade", PropertyType::Button,
     static_cast<int>(SoundId::BuyUpgrade), 0.0f, 0.0f},
    {"SFX Soundboard", "Sheepdog Bark", PropertyType::Button,
     static_cast<int>(SoundId::SheepdogBark), 0.0f, 0.0f},
});

}  // namespace sim
