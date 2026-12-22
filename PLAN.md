# Plan: Isometric Sheep Herder

## Project Conventions (read before picking a task)
- **Arena & Pasture**: Playable area is `[-10, 10]` on X and Z. `sim::Pasture` is a 10x10 grid (`kPastureTileSize = 2.0f`) with tile grass in `0.0..1.0`. A level completes when `totalRemaining() <= 0.01f`.
- **Architecture & Views**: `src/sim/` (`sheep_sim`) is pure C++20 + EnTT with zero Raylib/Emscripten headers. Views (`src/view_raylib/` and `src/view_web/`) read `sim::UiSnapshot` and emit `sim::UiCommand` via `World::dispatch()`.
- **File Budget**: Keep every `.hpp` and `.cpp` file under 250 lines. Place new subsystems in dedicated small files (`sound_fx.hpp/.cpp`, etc.).
- **Tests**: Add Catch2 tests in `tests/test_*.cpp` (`#include <catch2/catch_test_macros.hpp>` and `<catch2/catch_approx.hpp>`), linked only to `sheep_sim`.
- **Slicing**: Every task touches at most 2 files and leaves the build green. A header may declare a function that the next task defines, provided it is not called until defined.
- **Verification**: Sim tasks must pass `cmake -B build -G Ninja && cmake --build build -j12 && ctest --test-dir build --output-on-failure`. Native view tasks must also pass `xvfb-run -a ./build/sheep_herder --headless-frames=3`. Web tasks must also pass `emcmake cmake -B build-web -G Ninja && cmake --build build-web -j12`.

## Milestone 5 - Grass-Seeking Polish, Tuning Shortcuts, Procedural PCM Audio & Game Feel

## Phase 8A - Grass-seeking fallback & codebase cleanup
- [x] Normalize grass-seeking attraction for sparse end-of-level tiles (files: src/sim/pasture.cpp, tests/test_pasture.cpp)
  - Update `findNearestGrass(const Pasture& pasture, const Position& from, float minAmount, Position& outCenter)` in `src/sim/pasture.cpp`: first search for the nearest tile with `tileAmount(ix, iz) > minAmount`; if none qualifies, fall back to the tile with the maximum positive `tileAmount(ix, iz) > 0.0f` (breaking ties by closest distance to `from`) so the last remaining sparse tiles always attract sheep with full steering weight.
  - Update `TEST_CASE("findNearestGrass skips depleted and sparse tiles")` in `tests/test_pasture.cpp` (and add a `SECTION` verifying that when only a `0.02f` tile remains above `0.0f`, `findNearestGrass` returns `true` with that tile's center, and returns `false` only when all tiles are `0.0f`).

## Phase 8B - Native & Web tuning shortcuts + clipboard export
- [x] Re-enable F1-F3 dev hotkeys inside native tuning panel (files: src/view_raylib/tuning_panel.cpp)
  - In `drawTuningPanel()` in `src/view_raylib/tuning_panel.cpp`, when `visible` is true and `!ImGui::GetIO().WantTextInput`, handle `IsKeyPressed(KEY_F1)` (push `DevAddMoney` `50.0f`), `IsKeyPressed(KEY_F2)` (push `DevClearGrass`), and `IsKeyPressed(KEY_F3)` (push `DevJumpLevel` `3`), and show `[F1]`, `[F2]`, `[F3]` labels on the Dev Actions buttons.
  - Keep `src/view_raylib/tuning_panel.cpp` under 250 lines and verify with `xvfb-run -a ./build/sheep_herder --headless-frames=3`.
- [x] Fix web Tune drawer shortcuts and add Copy C++ Defaults button (files: src/view_web/index.html)
  - In `src/view_web/index.html`, attach a `window.addEventListener('keydown', ..., true)` capture listener (so Emscripten GLFW doesn't swallow keys) that toggles `#tune-drawer` on `KeyT` (ignoring when focus is inside an `<input>`), and triggers `+$50` (`Digit1`), `Clear Grass` (`Digit2`), and `Level 3` (`Digit3`) while `#tune-drawer` is open.
  - Add a `"Copy C++ Defaults"` button inside `#tune-drawer` that formats all current tuning sliders as `fieldName = value.toFixed(3) + 'f';` lines and copies them via `navigator.clipboard.writeText(...)` with a brief `"Copied!"` status label.
  - Verify `emcmake cmake -B build-web -G Ninja && cmake --build build-web -j12` passes cleanly.

## Phase 8C - Procedural Game Boy PCM audio engine
- [x] Emit SoundEvent queue from sim::World (files: src/sim/ui_contract.hpp, src/sim/world.hpp)
  - In `src/sim/ui_contract.hpp`, define `enum class SoundId { BuySheep, MergeSheep, GrazeTick, SheepBaa, WolfGrowl, WolfCatch, LevelComplete, GameOver };` and `struct SoundEvent { SoundId id; int tier{1}; float pan{0.0f}; };`, plus `std::vector<SoundEvent> events;` on `UiSnapshot`.
  - In `src/sim/world.hpp` ONLY (do not touch `world.cpp` yet), add `mutable std::vector<SoundEvent> pendingSounds_;`, `float baaTimer_{0.0f};`, `float grazeSoundTimer_{0.0f};`, an inline helper `void pushSound(SoundId id, int tier = 1, float pan = 0.0f) { pendingSounds_.push_back(SoundEvent{id, tier, pan}); }`, and drain `pendingSounds_` into `snap.events` inside `World::snapshot()`.
- [x] Wire sound event emission in world.cpp (files: src/sim/world.cpp, tests/test_ui_contract.cpp)
  - In `src/sim/world.cpp` ONLY (do not touch `wolf_ai.cpp`), call `pushSound(SoundId::BuySheep, tier)` in `buySheep`, `pushSound(SoundId::MergeSheep, tier + 1)` in `resolveMerges`, `pushSound(SoundId::LevelComplete)` on level completion, and `pushSound(SoundId::GameOver)` on game over.
  - In `World::update`, check `sheepCount()` before and after `updateWolves(registry_, dt)` and call `pushSound(SoundId::WolfCatch)` if `sheepCount()` decreased; also tick `baaTimer_`, `grazeSoundTimer_`, and a `wolfGrowlTimer_` (when `wolfCount() > 0`) to emit throttled periodic `SheepBaa` (using highest active tier), `GrazeTick` (when grazing occurred), and `WolfGrowl` events.
  - Add `TEST_CASE("snapshot drains gameplay sound events")` in `tests/test_ui_contract.cpp` asserting `BuySheep` is emitted once on purchase and drained on the next `snapshot()` call.
- [x] Synthesize Game Boy PCM sound effects in view_raylib (files: src/view_raylib/sound_fx.hpp, src/view_raylib/sound_fx.cpp)
  - Create `src/view_raylib/sound_fx.hpp` (`#pragma once`, `<vector>`, `"sim/ui_contract.hpp"`) declaring in `namespace view_raylib`: `void initSoundFx();`, `void playSoundEvents(const std::vector<sim::SoundEvent>& events);`, and `void shutdownSoundFx();`.
  - Create `src/view_raylib/sound_fx.cpp` (`#include "raylib.h"`, `<cmath>`, `<cstdint>`, `<vector>`) synthesizing short 22050Hz 16-bit mono `Wave` buffers at init using square/triangle/noise chiptune waveforms (rising arpeggio for `MergeSheep`/`LevelComplete`, pitch-scaled triangle bleat by `tier` for `SheepBaa`, low square/noise sweep for `WolfGrowl`/`WolfCatch`, crisp blip for `BuySheep`/`GrazeTick`).
  - Populate each `Wave` from a local `std::vector<int16_t>` (`Wave{static_cast<unsigned int>(buf.size()), 22050, 16, 1, buf.data()}`), call `LoadSoundFromWave(wave)`, and let `std::vector` free the temporary buffer (never call `UnloadWave` on `std::vector`-backed memory). Guard `playSoundEvents` and `shutdownSoundFx` with `IsAudioDeviceReady()`.
  - In `shutdownSoundFx()`, check `if (IsSoundValid(sound)) UnloadSound(sound);` (do not access `sound.audioBuffer`, which was removed in Raylib 5.5).
- [x] Hook sound_fx into native and web main loops (files: src/main_native.cpp, src/main_web.cpp)
  - Include `"view_raylib/sound_fx.hpp"` in both files. In `src/main_native.cpp`, call `InitAudioDevice()` and `view_raylib::initSoundFx()` after `InitWindow` when `headlessFrames < 0`, capture `const sim::UiSnapshot snap = world.snapshot();` each frame to pass `snap` to `drawHud(snap)` and `view_raylib::playSoundEvents(snap.events)`, and call `view_raylib::shutdownSoundFx()` + `CloseAudioDevice()` on exit.
  - In `src/main_web.cpp`, initialize audio lazily inside `updateFrame()` on the first user gesture (`if (!IsAudioDeviceReady() && (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || GetKeyPressed() != 0)) { InitAudioDevice(); view_raylib::initSoundFx(); }`), and call `view_raylib::playSoundEvents(world.snapshot().events)` each frame.
  - Verify both native (`ctest` + `xvfb-run`) and `build-web` builds pass cleanly.

## Phase 8D - 3D visual cues and mobile touch parity
- [x] Add 3D cursor flee ring and wolf cooldown visual cues (files: src/view_raylib/world_renderer.cpp)
  - In `src/view_raylib/world_renderer.cpp`, when `world.state() == sim::GameState::Playing`, draw a translucent ground ring (`DrawCircle3D(Vector3{cursor.x, 0.03f, cursor.z}, world.tuning().fleeRadius, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, Fade(SKYBLUE, 0.45f))`) around the player cursor, and draw a subtle ring (`DrawCircle3D(Vector3{pos.x, 0.04f, pos.z}, 0.75f, Vector3{1.0f, 0.0f, 0.0f}, 90.0f, Fade(ORANGE, 0.5f))`) around any wolf with `wolf.cooldown > 0.0f`.
  - Keep `src/view_raylib/world_renderer.cpp` under 250 lines and verify with `xvfb-run -a ./build/sheep_herder --headless-frames=3`.
- [x] Add mobile touch pointer drag and flock tier badges to web HUD (files: src/view_web/index.html)
  - In `src/view_web/index.html`, forward `touchstart` and `touchmove` events on `#canvas` to mouse move events (or update canvas pointer coordinates) with `touch-action: none` on `#canvas` so mobile touch dragging herds sheep smoothly without scrolling the page.
  - Render compact flock tier count badges (`T1: x`, `T2: x`, ...) and a smooth grass-cleared progress bar in the web HUD from `snap.tierCounts` and `snap.grassRemaining / snap.grassCapacity`, and verify `build-web` compiles cleanly.
