#include <emscripten/bind.h>
#include <emscripten/val.h>

#include <string>

#include "sim/property_grid.hpp"
#include "sim/ui_contract.hpp"
#include "sim/world.hpp"

sim::World& webWorld();
void unlockWebAudio();

namespace {

emscripten::val tuningToJs(const sim::TuningConfig& tuning) {
  auto out = emscripten::val::object();
  out.set("separationRadius", tuning.separationRadius);
  out.set("alignmentRadius", tuning.alignmentRadius);
  out.set("cohesionRadius", tuning.cohesionRadius);
  out.set("separationWeight", tuning.separationWeight);
  out.set("alignmentWeight", tuning.alignmentWeight);
  out.set("cohesionWeight", tuning.cohesionWeight);
  out.set("fleeRadius", tuning.fleeRadius);
  out.set("fleeWeight", tuning.fleeWeight);
  out.set("grassSeekWeight", tuning.grassSeekWeight);
  out.set("grassArriveRadius", tuning.grassArriveRadius);
  out.set("steeringFleeRadius", tuning.steeringFleeRadius);
  out.set("grassSeekMinAmount", tuning.grassSeekMinAmount);
  out.set("wolfSpeedScale", tuning.wolfSpeedScale);
  out.set("wolfCooldown", tuning.wolfCooldown);
  out.set("wolfCatchRadius", tuning.wolfCatchRadius);
  out.set("startingMoney", tuning.startingMoney);
  out.set("sheepPrice", tuning.sheepPrice);
  out.set("payoutPerLevel", tuning.payoutPerLevel);
  out.set("mergeThreshold", tuning.mergeThreshold);
  out.set("grazeSpeedScale", tuning.grazeSpeedScale);
  out.set("levelIntroSeconds", tuning.levelIntroSeconds);
  out.set("velocityDamping", tuning.velocityDamping);
  out.set("grassLockSeconds", tuning.grassLockSeconds);
  out.set("whistleBonusPerLevel", tuning.whistleBonusPerLevel);
  out.set("yieldBonusPerLevel", tuning.yieldBonusPerLevel);
  out.set("sheepdogSpeed", tuning.sheepdogSpeed);
  out.set("sfxMasterVolume", tuning.sfxMasterVolume);
  return out;
}

emscripten::val snapshotToJs(const sim::UiSnapshot& snap) {
  auto out = emscripten::val::object();
  out.set("state", std::string(sim::gameStateName(snap.state)));
  out.set("level", snap.level);
  out.set("money", snap.money);
  out.set("lastPayout", snap.lastPayout);
  out.set("grassRemaining", snap.grassRemaining);
  out.set("grassCapacity", snap.grassCapacity);
  out.set("sheepCount", snap.sheepCount);
  out.set("wolfCount", snap.wolfCount);
  out.set("canBuySheep", snap.canBuySheep);
  out.set("sheepPrice", snap.sheepPrice);

  auto upgradeLevels = emscripten::val::array();
  upgradeLevels.set(0, snap.upgrades.whistleLevel);
  upgradeLevels.set(1, snap.upgrades.yieldLevel);
  upgradeLevels.set(2, snap.upgrades.sheepdogLevel);
  out.set("upgradeLevels", upgradeLevels);

  auto upgradeCosts = emscripten::val::array();
  for (int id = 0; id < 3; ++id) {
    upgradeCosts.set(id, snap.upgradeCosts[id]);
  }
  out.set("upgradeCosts", upgradeCosts);

  auto tiers = emscripten::val::array();
  for (int tier = 0; tier <= sim::kMaxSheepTier; ++tier) {
    tiers.set(tier, snap.tierCounts[tier]);
  }
  out.set("tierCounts", tiers);
  out.set("tuning", tuningToJs(snap.tuning));
  return out;
}

}  // namespace

emscripten::val getPropertyGrid() {
  auto out = emscripten::val::array();
  int index = 0;
  for (const auto& item : sim::kPropertyGrid) {
    auto entry = emscripten::val::object();
    entry.set("section", std::string(item.section));
    entry.set("label", std::string(item.label));
    entry.set("type", item.type == sim::PropertyType::Float ? "float" : "button");
    entry.set("key", static_cast<int>(item.key));
    entry.set("min", item.min);
    entry.set("max", item.max);
    out.set(index++, entry);
  }
  return out;
}

emscripten::val getSnapshot() { return snapshotToJs(webWorld().snapshot()); }

void sendCommand(int type, float value, int intValue) {
  unlockWebAudio();

  sim::UiCommand command;
  command.type = static_cast<sim::UiCommand::Type>(type);
  command.value = value;
  command.intValue = intValue;
  webWorld().dispatch(command);
}

EMSCRIPTEN_BINDINGS(web_ui_bridge) {
  emscripten::function("getPropertyGrid", &getPropertyGrid);
  emscripten::function("getSnapshot", &getSnapshot);
  emscripten::function("sendCommand", &sendCommand);
}
