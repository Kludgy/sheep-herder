# Plan: Isometric Sheep Herder

## Project Conventions (read before picking a task)
- **Arena & Pasture**: Playable area is `[-10, 10]` on X and Z. `sim::Pasture` is a 10x10 grid (`kPastureTileSize = 2.0f`) with tile grass in `0.0..1.0`. A level completes when `totalRemaining() <= 0.01f`.
- **Architecture & Views**: `src/sim/` (`sheep_sim`) is pure C++20 + EnTT with zero Raylib/Emscripten headers. Views (`src/view_raylib/` and `src/view_web/`) read `sim::UiSnapshot` and emit `sim::UiCommand` via `World::dispatch()`.
- **File Budget**: Keep every `.hpp` and `.cpp` file under 250 lines. Place new subsystems in dedicated small files (`sound_fx.hpp/.cpp`, etc.).
- **Tests**: Add Catch2 tests in `tests/test_*.cpp` (`#include <catch2/catch_test_macros.hpp>` and `<catch2/catch_approx.hpp>`), linked only to `sheep_sim`.
- **Slicing**: Every task touches at most 2 files and leaves the build green. A header may declare a function that the next task defines, provided it is not called until defined.
- **Verification**: Sim tasks must pass `cmake -B build -G Ninja && cmake --build build -j12 && ctest --test-dir build --output-on-failure`. Native view tasks must also pass `xvfb-run -a ./build/sheep_herder --headless-frames=3`. Web tasks must also pass `emcmake cmake -B build-web -G Ninja && cmake --build build-web -j12`.

## Milestone 7 - Unified Property Grid, Grazing Overhaul, WebAudio Fix & SFX Soundboard

## Phase 10A - Fix WebAudio, web keyboard shortcuts, and incremental SFX
- [x] Play C++ PCM buffers via WebAudio AudioBuffer on Emscripten (files: src/view_raylib/sound_fx.cpp, src/main_web.cpp)
  - Keep the existing C++ PCM sample generation (`std::vector<int16_t>`) shared for both native and web builds.
  - Under `#ifdef __EMSCRIPTEN__` in `src/view_raylib/sound_fx.cpp`, add two tiny `EM_JS` helpers: `int webAudioUpload(const float* ptr, int len, int rate)` (creates/resumes `window._sheepCtx = window._sheepCtx || new (window.AudioContext || window.webkitAudioContext)()`, copies `HEAPF32` slice into `ctx.createBuffer(1, len, rate)`, stores in `window._sheepBufs`, returns index) and `void webAudioPlay(int id, float pitch, float gain)` (resumes `ctx`, plays `AudioBufferSourceNode` with `playbackRate.value = pitch` through a `GainNode`). Convert each generated `std::vector<int16_t>` to `std::vector<float>` (`sample / 32768.0f`) and upload via `webAudioUpload` instead of calling `LoadSoundFromWave` when `__EMSCRIPTEN__` is defined.
  - In `src/main_web.cpp`, remove `InitAudioDevice()` from `unlockWebAudio()` (calling only `view_raylib::initSoundFx()`) so Raylib's `miniaudio` `ScriptProcessorNode` is never initialized on the web.
- [x] Add BuyUpgrade and SheepdogBark sound events and cooldown throttling (files: src/sim/ui_contract.hpp, src/view_raylib/sound_fx.cpp)
  - Append `BuyUpgrade` and `SheepdogBark` to `enum class SoundId` in `src/sim/ui_contract.hpp`.
  - In `src/view_raylib/sound_fx.cpp`, add distinct chiptune tones for `BuyUpgrade` and `SheepdogBark`, plus a per-`SoundId` cooldown gate (`0.08s` for `GrazeTick`, `1.1s` for `SheepBaa`, `1.4s` for `SheepdogBark`/`WolfGrowl`) and `±5%` pitch jitter on repeated ambient sounds so automation never fatigues.
- [x] Fix web keyboard shortcuts for Space, B, T, and dev keys (files: src/view_web/index.html)
  - In `src/view_web/index.html`, update the `window.addEventListener('keydown', ..., true)` capture handler (ignoring when `document.activeElement` is an `<input>`) to dispatch `Confirm` on `Space` (`e.preventDefault()`), `BuySheep` on `KeyB`, toggle `#tune-drawer` on `KeyT`, and trigger `+$50` (`Digit1`), `Clear Grass` (`Digit2`), and `Level 3` (`Digit3`) when `#tune-drawer` is open.
  - Verify `build-web` compiles cleanly.

## Phase 10B - Unified Property Grid & SFX Soundboard
- [x] Define PropertyGrid schema and expose upgrade/grazing tuning keys (files: src/sim/tuning.hpp, src/sim/property_grid.hpp)
  - In `src/sim/tuning.hpp`, add `float velocityDamping{0.92f};`, `float grassLockSeconds{2.5f};`, `float whistleBonusPerLevel{0.75f};`, `float yieldBonusPerLevel{0.25f};`, `float sheepdogSpeed{4.5f};`, and `float sfxMasterVolume{0.65f};` to `TuningConfig` and `TuningKey` (before `TuningKey::Count`).
  - Create `src/sim/property_grid.hpp` (`#pragma once`, `<array>`, `<string_view>`, `"sim/tuning.hpp"`, `"sim/ui_contract.hpp"`) defining `enum class PropertyType { Float, Button };`, `struct PropertyItem`, and `inline constexpr auto kPropertyGrid = std::to_array<PropertyItem>({...});` listing all `TuningKey` sliders (with `min`/`max` bounds) plus an `"SFX Soundboard"` section of `PropertyType::Button` entries for every `SoundId`.
- [x] Add PreviewSound command to UiCommand and World::dispatch (files: src/sim/ui_contract.hpp, src/sim/world.hpp)
  - Append `PreviewSound` to `UiCommand::Type` in `src/sim/ui_contract.hpp` (using `intValue` as `SoundId`).
  - In `src/sim/world.hpp`, handle `UiCommand::Type::PreviewSound` in `dispatch()` by calling `pushSound(static_cast<SoundId>(c.intValue))`, and emit `SoundId::BuyUpgrade` (instead of `BuySheep`) when `BuyUpgrade` succeeds.
- [x] Drive native ImGui tuning panel from kPropertyGrid (files: src/view_raylib/tuning_panel.cpp)
  - Refactor `src/view_raylib/tuning_panel.cpp` to iterate `sim::kPropertyGrid`: render `ImGui::SeparatorText(item.section)` on section changes, `ImGui::SliderFloat` for `PropertyType::Float`, and `ImGui::Button` (pushing `UiCommand::Type::PreviewSound`) for `PropertyType::Button` SFX soundboard items. Keep under 250 lines.
- [x] Drive web Tune drawer and SFX soundboard from kPropertyGrid (files: src/view_web/web_ui_bridge.cpp, src/view_web/index.html)
  - In `src/view_web/web_ui_bridge.cpp`, export `getPropertyGrid()` returning an `emscripten::val` array of `{ section, label, type, key, min, max }` from `sim::kPropertyGrid`.
  - In `src/view_web/index.html`, dynamically build the `#tune-drawer` sliders and SFX Soundboard preview buttons from `Module.getPropertyGrid()`, wiring buttons to `Module.sendCommand(8, 0, item.key)` (`PreviewSound`) and sliders to `SetTuning`.

## Phase 10C - Damped approach steering & locked target grazing
- [x] Add velocity damping and approach steering in boids and steering (files: src/sim/boids.hpp, tests/test_boids.cpp)
  - In `src/sim/boids.hpp` (`applyFlock`), multiply `vel.x` and `vel.z` by `std::pow(t.velocityDamping, dt * 60.0f)` before integrating `pos += vel * dt` so sheep decelerate smoothly instead of orbiting targets.
  - Update `TEST_CASE("applyFlock integrates a lone sheep")` in `tests/test_boids.cpp` to expect `Catch::Approx(std::pow(sim::TuningConfig{}.velocityDamping, 30.0f) * 0.5f)` (and add a `SECTION` confirming `velocityDamping = 1.0f` in `reg.ctx()` integrates to `0.5f`).
- [x] Add arrival deceleration in steering (files: src/sim/steering.cpp, tests/test_steering.cpp)
  - In `src/sim/steering.cpp`, scale grass-seeking acceleration smoothly within `t.grassArriveRadius * 2.0f` (arrival deceleration) so sheep settle onto their target patch instead of overshooting.
- [x] Implement 1/d scored grass selection and target-lock duration (files: src/sim/pasture.cpp, tests/test_pasture.cpp)
  - Add `bool findBestGrassPatch(const Pasture& pasture, const Position& from, float minAmount, Position& outCenter)` in `src/sim/pasture.cpp` scoring each non-depleted tile by `score = tileAmount(ix, iz) / (distance(from, tileCenter) + 1.0f)` and picking the highest score.
  - Add `TEST_CASE("findBestGrassPatch balances richness and proximity via 1/d law")` in `tests/test_pasture.cpp`.
- [ ] Add PreviewSound command to UiCommand and World::dispatch (files: src/sim/ui_contract.hpp, src/sim/world.hpp)
  - Append `PreviewSound` (`= 8`) to `UiCommand::Type` in `src/sim/ui_contract.hpp` (using `intValue` as `SoundId`).
  - In `src/sim/world.hpp`, handle `UiCommand::Type::PreviewSound` in `dispatch()` by calling `pushSound(static_cast<SoundId>(c.intValue))`, and emit `SoundId::BuyUpgrade` when `BuyUpgrade` succeeds.
- [ ] Lock sheep grazing targets and restrict grazing to target patch (files: src/sim/components.hpp, src/sim/world.cpp)
  - In `src/sim/components.hpp`, add `int targetTileX{-1}; int targetTileZ{-1}; float targetLockTimer{0.0f};` to `struct Sheep`.
  - In `src/sim/world.cpp` (`World::graze`), keep each sheep locked to `(targetTileX, targetTileZ)` until `targetLockTimer <= 0.0f` or that tile is depleted (`<= 0.001f`), re-selecting via `findBestGrassPatch` for `tuning_.grassLockSeconds`, and only call `pasture_.graze(...)` when the sheep is within `kPastureTileSize * 0.85f` of its locked target tile center.
