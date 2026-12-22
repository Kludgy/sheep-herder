# Plan: Isometric Sheep Herder

## Project Conventions (read before picking a task)
- **Arena & Pasture**: Playable area is `[-10, 10]` on X and Z. `sim::Pasture` is a 10x10 grid (`kPastureTileSize = 2.0f`) with tile grass in `0.0..1.0`. A level completes when `totalRemaining() <= 0.01f`.
- **Architecture & Views**: `src/sim/` (`sheep_sim`) is pure C++20 + EnTT with zero Raylib/Emscripten headers. Views (`src/view_raylib/` and `src/view_web/`) read `sim::UiSnapshot` and emit `sim::UiCommand` via `World::dispatch()`.
- **File Budget**: Keep every `.hpp` and `.cpp` file under 250 lines. Place new subsystems in dedicated small files (`sound_fx.hpp/.cpp`, etc.).
- **Tests**: Add Catch2 tests in `tests/test_*.cpp` (`#include <catch2/catch_test_macros.hpp>` and `<catch2/catch_approx.hpp>`), linked only to `sheep_sim`.
- **Slicing**: Every task touches at most 2 files and leaves the build green. A header may declare a function that the next task defines, provided it is not called until defined.
- **Verification**: Sim tasks must pass `cmake -B build -G Ninja && cmake --build build -j12 && ctest --test-dir build --output-on-failure`. Native view tasks must also pass `xvfb-run -a ./build/sheep_herder --headless-frames=3`. Web tasks must also pass `emcmake cmake -B build-web -G Ninja && cmake --build build-web -j12`.

## Milestone 6 - WebAudio Gesture Unlock & Incremental Upgrades

## Phase 9A - WebAudio gesture unlock and dedicated sound-event drain
- [x] Separate drainSoundEvents from snapshot on sim::World (files: src/sim/world.hpp, tests/test_ui_contract.cpp)
  - In `src/sim/world.hpp`, add `std::vector<SoundEvent> drainSoundEvents()` (which moves `pendingSounds_` into a local vector, clears `pendingSounds_`, and returns it) and remove the `pendingSounds_` drain from `World::snapshot() const` so polling `snapshot()` never steals queued audio events.
  - Update `TEST_CASE("snapshot drains gameplay sound events")` in `tests/test_ui_contract.cpp` to call `world.drainSoundEvents()` and assert `BuySheep` is returned once and drained on the next call.
- [x] Update native main loop to use drainSoundEvents (files: src/main_native.cpp)
  - In `src/main_native.cpp`, replace `snap.events` with `view_raylib::playSoundEvents(world.drainSoundEvents());` each frame.
  - Verify `cmake -B build -G Ninja && cmake --build build -j12 && ctest --test-dir build --output-on-failure` and `xvfb-run -a ./build/sheep_herder --headless-frames=3` pass cleanly.
- [ ] Unlock WebAudio synchronously on user gestures (files: src/main_web.cpp, src/view_web/web_ui_bridge.cpp)
  - In `src/main_web.cpp`, define external-linkage `void unlockWebAudio()` (`if (!IsAudioDeviceReady()) { InitAudioDevice(); view_raylib::initSoundFx(); }`), plus three `EM_BOOL` callbacks (`onMouseDown(int, const EmscriptenMouseEvent*, void*)`, `onTouchStart(int, const EmscriptenTouchEvent*, void*)`, `onKeyDown(int, const EmscriptenKeyboardEvent*, void*)`) that call `unlockWebAudio()` and return `EM_FALSE`, registered in `main()` on `EMSCRIPTEN_EVENT_TARGET_WINDOW` via `emscripten_set_mousedown_callback`, `emscripten_set_touchstart_callback`, and `emscripten_set_keydown_callback`. Replace `world.snapshot().events` in `updateFrame()` with `world.drainSoundEvents()`.
  - In `src/view_web/web_ui_bridge.cpp`, forward-declare `void unlockWebAudio();` and call `unlockWebAudio();` at the start of `sendCommand(...)`.
  - Verify `emcmake cmake -B build-web -G Ninja && cmake --build build-web -j12` passes cleanly.

## Phase 9B - Incremental upgrades (Whistle Radius, Pasture Yield, Sheepdog)
- [ ] Define upgrade state and costs in sim::upgrades (files: src/sim/upgrades.hpp, tests/test_upgrades.cpp)
  - Create `src/sim/upgrades.hpp` (`#pragma once`, `<algorithm>`, `<cmath>`) in `namespace sim` with `enum class UpgradeId : int { WhistleRadius = 0, PastureYield = 1, Sheepdog = 2, Count = 3 };` and `struct UpgradeState { int whistleLevel{0}; int yieldLevel{0}; int sheepdogLevel{0}; };`.
  - Add inline helpers: `int upgradeLevel(const UpgradeState& u, UpgradeId id)`, `int upgradeCost(const UpgradeState& u, UpgradeId id)` (`15 * (1 << lvl)`), `float whistleRadiusBonus(const UpgradeState& u)` (`0.75f * whistleLevel`), `float yieldMultiplier(const UpgradeState& u)` (`1.0f + 0.25f * yieldLevel`), and `bool purchaseUpgrade(UpgradeState& u, UpgradeId id, float& money)` (checks `money >= cost`, deducts cost, increments level, returns `true`).
  - Add `TEST_CASE("upgrade costs scale exponentially and deduct money")` in `tests/test_upgrades.cpp`.
- [ ] Wire upgrades into World economy and UI contract (files: src/sim/ui_contract.hpp, src/sim/world.hpp)
  - In `src/sim/ui_contract.hpp`, include `"sim/upgrades.hpp"`, append `BuyUpgrade` as the last enumerator (`= 7`) in `UiCommand::Type`, and add `UpgradeState upgrades{};` plus `std::array<int, 3> upgradeCosts{15, 15, 15};` to `UiSnapshot`.
  - In `src/sim/world.hpp`, hold `UpgradeState upgrades_{};` (reset in `resetRun()`), populate `snap.upgrades` and `snap.upgradeCosts` in `snapshot()`, and handle `UiCommand::Type::BuyUpgrade` in `dispatch()` via `purchaseUpgrade(upgrades_, ..., money_)` (emitting `SoundId::BuySheep` on success).
- [ ] Apply WhistleRadius and PastureYield in world.cpp (files: src/sim/world.cpp, tests/test_upgrades.cpp)
  - In `src/sim/world.cpp`, compute effective flee radius `tuning_.fleeRadius + whistleRadiusBonus(upgrades_)` when syncing `TuningConfig` into `registry_.ctx()`, and multiply grazing speed in `World::graze` by `yieldMultiplier(upgrades_)`.
  - Add `TEST_CASE("PastureYield upgrade increases grass eaten per second")` in `tests/test_upgrades.cpp` verifying faster pasture depletion after `BuyUpgrade` for `UpgradeId::PastureYield`.
- [ ] Implement Sheepdog component and AI helpers (files: src/sim/wolf_ai.hpp, src/sim/wolf_ai.cpp)
  - In `src/sim/wolf_ai.hpp` ONLY (do not touch `components.hpp` or `world.cpp`), define `struct Sheepdog { float speed{4.5f}; };` and declare `void spawnSheepdogEntities(entt::registry& registry, int count);` and `void updateSheepdogs(entt::registry& registry, const Pasture& pasture, float dt);` in `namespace sim`.
  - In `src/sim/wolf_ai.cpp`, implement `spawnSheepdogEntities` (spawning `count` entities with `Sheepdog`, `Position`, and `Velocity` inside the arena) and `updateSheepdogs` (moving each `Sheepdog` toward the sheep farthest from its nearest grassy tile via `findNearestGrass` and nudging sheep within `3.0f` units toward that grass target).
- [ ] Wire Sheepdogs into World update and level start (files: src/sim/world.cpp, tests/test_upgrades.cpp)
  - In `src/sim/world.cpp` ONLY, call `spawnSheepdogEntities(registry_, upgrades_.sheepdogLevel);` in `World::startLevel` and call `updateSheepdogs(registry_, pasture_, dt);` in `World::update`.
  - Add `TEST_CASE("Sheepdog upgrade spawns dogs on level start")` in `tests/test_upgrades.cpp` verifying that purchasing `UpgradeId::Sheepdog` and calling `confirm()` / `startLevel` spawns a `sim::Sheepdog` entity.
- [ ] Render Sheepdogs in world_renderer (files: src/view_raylib/world_renderer.cpp)
  - In `src/view_raylib/world_renderer.cpp`, draw each `sim::Sheepdog` entity as a brown cube (`Color{139, 90, 43, 255}`) with a subtle herding ring (`DrawCircle3D` rotated flat on XZ). Keep under 250 lines.
- [ ] Add upgrade buttons to native HUD (files: src/view_raylib/native_ui.cpp)
  - In `src/view_raylib/native_ui.cpp`, render 3 compact upgrade buttons (`Whistle`, `Yield`, `Dog`) below the `Buy Sheep [B]` button during `Playing`, emitting `UiCommand::Type::BuyUpgrade` (`intValue` `0`, `1`, `2`) when clicked and affordable. Keep under 250 lines.
- [ ] Add upgrade buttons to web HUD (files: src/view_web/web_ui_bridge.cpp, src/view_web/index.html)
  - In `src/view_web/web_ui_bridge.cpp`, export `upgradeLevels` and `upgradeCosts` arrays on `getSnapshot()`.
  - In `src/view_web/index.html`, render responsive `Whistle`, `Yield`, and `Dog` upgrade buttons next to `Buy Sheep` that display level + cost, disable when `money < cost`, and call `Module.sendCommand(7, 0, id)` on click; verify `build-web` compiles cleanly.
