# Plan Archive: Isometric Sheep Herder

## Phase 0 - Project scaffold
- [x] CMake project with FetchContent (EnTT, Raylib, Catch2) and Ninja build
- [x] `sheep_sim` headless static library with EnTT-backed `sim::World`
- [x] `sheep_herder` executable with raylib isometric whitebox renderer
- [x] `--headless-frames=N` flag in `src/main.cpp` for CI smoke runs
- [x] `test_sim` Catch2 target registered with ctest

## Phase 1 - Flock and player input
- [x] Ground-plane cursor raycast and player marker
- [x] Boids flocking (separation, alignment, cohesion)
- [x] Flee behaviour away from the cursor

## Phase 2 - Economy and merging
- [x] Buy Tier 1 sheep with money
- [x] Auto-merge 10 tier-N sheep into 1 tier-(N+1) sheep (add Catch2 test for Tier 2 -> Tier 3 and cascading 100 Tier 1 -> Tier 3 in tests/test_sim.cpp; avoid erasing from std::vector while iterating)
- [x] Level payout scaling and level advance on quota 0: in src/sim/world.cpp, when grassQuota_ <= 0.0f during update(), add scaled payout (config_.payout * level_) to money_ and immediately call startLevel(level_ + 1) (scaling grassQuota and payout upward); update Catch2 tests in tests/test_sim.cpp to assert money() increased and level() == 2 after quota reaches 0 (files: src/sim/world.hpp, src/sim/world.cpp, tests/test_sim.cpp)

## Phase 3 - Wolves
- [x] Spawn `max(0, level - 2)` wolves from level 3
- [x] Create wolf_ai header + spawn function (files: src/sim/wolf_ai.hpp, src/sim/wolf_ai.cpp). In `wolf_ai.hpp`: `#pragma once`, the same entt include used by `src/sim/world.hpp`, `#include "sim/components.hpp"`. In `namespace sim` add `inline constexpr float kWolfHuntCooldown = 30.0f;`, `inline constexpr float kWolfCatchRadius = 0.6f;` and declare exactly: `void spawnWolfEntities(entt::registry& registry, int count);`, `void tickWolfCooldowns(entt::registry& registry, float dt);`, `entt::entity findNearestSheep(const entt::registry& registry, const Position& from);`, `void chaseNearestSheep(entt::registry& registry, float dt);`, `void resolveWolfCatches(entt::registry& registry);`, `void updateWolves(entt::registry& registry, float dt);`. In `wolf_ai.cpp` include `"sim/wolf_ai.hpp"` and define ONLY `spawnWolfEntities`: for `i` in `[0, count)` do `const auto e = registry.create(); registry.emplace<Wolf>(e); registry.emplace<Position>(e, Position{12.0f + 2.0f * static_cast<float>(i), 12.0f}); registry.emplace<Velocity>(e);`. The other five are only declared (later tasks define them). No raylib includes.
- [x] Register wolf_ai.cpp in CMake (files: CMakeLists.txt): add `src/sim/wolf_ai.cpp` to the `sheep_sim` static library sources. If `sheep_sim` already uses `file(GLOB ... src/sim/*.cpp)`, make no edit and just re-run `cmake -B build -G Ninja`. Verify with the full build + ctest loop.
- [x] Delegate World::spawnWolves (files: src/sim/world.cpp): add `#include "sim/wolf_ai.hpp"`; replace the whole body of `void World::spawnWolves()` with the single line `spawnWolfEntities(registry_, config_.wolves);`. Keep the signature in `world.hpp` unchanged; change nothing else.
- [x] Implement cooldown tick (files: src/sim/wolf_ai.cpp): define `void tickWolfCooldowns(entt::registry& registry, float dt)`: `for (entt::entity e : registry.view<Wolf>()) { auto& wolf = registry.get<Wolf>(e); wolf.cooldown = std::max(0.0f, wolf.cooldown - dt); }`. Add `#include <algorithm>`.
- [x] Test cooldown tick (files: tests/test_sim.cpp): add `#include "sim/wolf_ai.hpp"` and `#include <catch2/catch_approx.hpp>` if absent. New `TEST_CASE("wolf cooldown ticks down and clamps at zero")`: `entt::registry reg;` create one entity with `reg.emplace<sim::Wolf>(e)`, set `reg.get<sim::Wolf>(e).cooldown = 5.0f`; `sim::tickWolfCooldowns(reg, 2.0f)` -> `Catch::Approx(3.0f)`; `sim::tickWolfCooldowns(reg, 10.0f)` -> `Catch::Approx(0.0f)`.
- [x] Implement nearest-sheep query (files: src/sim/wolf_ai.cpp): define `entt::entity findNearestSheep(const entt::registry& registry, const Position& from)`. Plain loop `for (entt::entity e : registry.view<Sheep>())` (same style as `World::sheepCountOfTier`), read `registry.get<Position>(e)`, compute `dx = p.x - from.x`, `dz = p.z - from.z`, `distSq = dx*dx + dz*dz`, keep the smallest. Start with `entt::entity best{entt::null}` and `float bestDistSq = std::numeric_limits<float>::max();` (add `#include <limits>`). Return `best` (stays `entt::null` when there are no sheep).
- [x] Implement wolf chase (files: src/sim/wolf_ai.cpp): define `void chaseNearestSheep(entt::registry& registry, float dt)`. For each `e` in `registry.view<Wolf, Position>()`: skip if `wolf.cooldown > 0.0f`; `const entt::entity target = findNearestSheep(registry, pos);` skip if `target == entt::null`; `dx/dz` = target position minus wolf position; `dist = std::sqrt(dx*dx + dz*dz)`; skip if `dist <= 0.0f`; `step = std::min(wolf.speed * dt, dist)`; `pos.x += dx / dist * step; pos.z += dz / dist * step;`. Add `#include <cmath>` and `<algorithm>`. Do not touch `Velocity`; do not destroy entities here.
- [x] Test wolf chase (files: tests/test_sim.cpp): new `TEST_CASE("wolf moves toward nearest sheep at its speed")` using a raw `entt::registry reg`. Wolf at `Position{0,0}` (default `Wolf`, speed 3.0f); sheep A `reg.emplace<sim::Sheep>(s, sim::Sheep{1, 1.0f})` at `Position{5,0}`; sheep B at `Position{0,20}`. After `sim::chaseNearestSheep(reg, 1.0f)` expect wolf `x == Approx(3.0f)` and `z == Approx(0.0f)`. Second SECTION: wolf with `cooldown = 5.0f` does not move.
- [x] Implement catch + cooldown (files: src/sim/wolf_ai.cpp): define `void resolveWolfCatches(entt::registry& registry)`. First copy wolves into `std::vector<entt::entity> wolves` from `registry.view<Wolf, Position>()` (never destroy while iterating a view; add `#include <vector>`). For each wolf `w`: skip if `registry.get<Wolf>(w).cooldown > 0.0f`; `target = findNearestSheep(registry, registry.get<Position>(w))`; if `target == entt::null` break; compute `distSq` between wolf and target; if `distSq <= kWolfCatchRadius * kWolfCatchRadius` then `registry.destroy(target); registry.get<Wolf>(w).cooldown = kWolfHuntCooldown;`.
- [x] Test catch + cooldown (files: tests/test_sim.cpp): new `TEST_CASE("wolf eats one sheep on contact then enters 30s cooldown")` using a raw `entt::registry reg`. Wolf at `Position{0,0}`; sheep near at `Position{0.2f,0}`, sheep far at `Position{8,0}`. After `sim::resolveWolfCatches(reg)`: `reg.view<sim::Sheep>().size() == 1` and wolf cooldown `== Approx(sim::kWolfHuntCooldown)`. Add a third sheep at `Position{0.1f,0}`, call again: sheep count is still 2 (wolf on cooldown eats nothing).
- [x] Implement updateWolves aggregator (files: src/sim/wolf_ai.cpp): define `void updateWolves(entt::registry& registry, float dt)` that calls, in this order, `tickWolfCooldowns(registry, dt);`, `chaseNearestSheep(registry, dt);`, `resolveWolfCatches(registry);`.
- [x] Wire wolves into World::update (files: src/sim/world.cpp): in `World::update(float dt)` add the line `updateWolves(registry_, dt);` immediately after `flock(dt);` (before `graze(dt);`). `#include "sim/wolf_ai.hpp"` is already present from the delegate task.
- [x] Test wolves in World::update (files: tests/test_sim.cpp): new `TEST_CASE("wolves approach sheep during world update")`: `sim::World world; world.startLevel(3); world.buySheep(1);` (wolf spawns at (12,12), sheep at (0,0)). Call `world.update(0.5f)`. Read the wolf via `world.registry().view<sim::Wolf, sim::Position>()`; expect `world.wolfCount() == 1`, `pos.x < 12.0f`, `pos.z < 12.0f`, and `world.sheepCount() == 1`.

## Phase 4 - Polish
- [x] Remove const_cast: in `Renderer::drawFrame` delete the lines that compute `cursor`, build `mutableWorld` and call `setCursor`; keep the signature `void drawFrame(const sim::World& world)`. In `src/main.cpp`, at the top of the frame loop before `world.update(dt)`, add `const sim::Position cursor = renderer.cursorGroundPosition(); world.setCursor(cursor.x, cursor.z);` (files: src/main.cpp, src/render/renderer.cpp)
- [x] Single camera helper: add `Camera3D makeCamera()` in the anonymous namespace of renderer.cpp returning the existing camera (position {12,12,12}, target {0,0,0}, up {0,1,0}, fovy 30, CAMERA_ORTHOGRAPHIC); use it in `cursorGroundPosition` and `drawFrame`; delete the unused local `Camera3D` in `Renderer::init` (files: src/render/renderer.cpp)
- [x] Extract HUD: add private `void drawHud(const sim::World& world) const;` to Renderer; move the existing `DrawText(TextFormat("Level %d  Grass %.1f  Money %.0f", ...), 12, 12, 20, DARKGRAY)` call into it; call `drawHud(world)` after `EndMode3D()` and before `EndDrawing()` (files: src/render/renderer.hpp, src/render/renderer.cpp)
- [x] HUD flock tiers: in `drawHud`, for tier t = 1..8 where `world.sheepCountOfTier(t) > 0`, draw `TextFormat("Tier %d x%d", t, (int)count)` at (12, 36 + 22*line) with `DrawText(..., 20, DARKGRAY)` (files: src/render/renderer.cpp)
- [x] Level banner: in `Renderer::drawHud`, while `world.bannerTimer() > 0.0f`, draw `TextFormat("Level %d", world.level())` and `TextFormat("Payout: +%.0f", world.lastPayout())` centred horizontally using `MeasureText(const char*, int)` with `width_` and `DrawText` at y = height_/3 and height_/3 + 40, size 32 (files: src/render/renderer.cpp)
- [x] Emscripten web build verification

## Milestone 2 - Pastures, Game Flow, and Dev Tools

## Phase 5A - Arena boundaries, fences, and the grass tile grid
- [x] Glob sources in CMake (files: CMakeLists.txt): make sure `sheep_sim` collects `file(GLOB SIM_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/sim/*.cpp)`, `sheep_herder` collects `src/main.cpp` + `file(GLOB RENDER_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/render/*.cpp)`, and `test_sim` collects `file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/*.cpp)`. If this is already how it works, make no edit. Re-run `cmake -B build -G Ninja` and the full loop. Keep the Emscripten block untouched.
- [x] Arena bounds helpers (files: src/sim/arena.hpp, tests/test_arena.cpp): new header, `#pragma once`, the same entt include as `wolf_ai.hpp`, `#include "sim/components.hpp"`, `#include <algorithm>`. In `namespace sim`: `inline constexpr float kArenaHalfExtent = 10.0f;`, `inline Position clampToArena(const Position& p)` (std::clamp x and z into `[-kArenaHalfExtent, kArenaHalfExtent]`), `inline bool isInsideArena(const Position& p)`. Test `TEST_CASE("clampToArena keeps positions inside the arena")`: `{15,-20}` -> `{10,-10}`; `{3,4}` unchanged; `isInsideArena({10,10})` true, `isInsideArena({10.1f,0})` false.
- [x] Clamp actors in a registry (files: src/sim/arena.hpp, tests/test_arena.cpp): add `inline void clampActorsToArena(entt::registry& registry)` that loops `for (entt::entity e : registry.view<Sheep, Position>())` and the same for `registry.view<Wolf, Position>()`. For each entity compute `const Position c = clampToArena(pos)`; if `c.x != pos.x` set `pos.x = c.x` and, via `registry.try_get<Velocity>(e)` (may be null), set `vel->x = 0.0f`; same for z. Never create or destroy entities. Test `TEST_CASE("clampActorsToArena clamps sheep and wolves and stops outward velocity")`: sheep at `{14,0}` with `Velocity{2,1}` -> pos `{10,0}`, vel `{0,1}`; wolf at `{-30,30}` -> `{-10,10}`; a sheep without a `Velocity` component at `{0,-11}` -> `{0,-10}` (no crash).
- [x] Apply the clamp in World::update (files: src/sim/world.cpp, tests/test_arena.cpp): add `#include "sim/arena.hpp"`; in `World::update` add `clampActorsToArena(registry_);` immediately after `updateWolves(registry_, dt);` (before `graze(dt);`). Test `TEST_CASE("world update keeps sheep inside the arena")`: `sim::World world; world.buySheep(1);` move the sheep via `world.registry().view<sim::Sheep, sim::Position>()` to `{50,-50}`, `world.update(0.1f)`, expect `std::abs(x) <= 10.0f` and `std::abs(z) <= 10.0f`.
- [x] Spawn wolves inside the arena (files: src/sim/wolf_ai.cpp, tests/test_sim.cpp): in `spawnWolfEntities` replace the position with `Position{9.0f - 1.5f * static_cast<float>(i % 12), 9.0f - 1.5f * static_cast<float>(i / 12)}` so every wolf starts inside `[-10, 10]`. Update the comment in `wolf_ai.hpp` only if it exists (do not edit that file otherwise). In `tests/test_sim.cpp` update "wolves approach sheep during world update" to expect `pos.x < 9.0f` and `pos.z < 9.0f`. Add `TEST_CASE("spawned wolves start inside the arena")`: `entt::registry reg; sim::spawnWolfEntities(reg, 30);` every wolf has `sim::isInsideArena(pos)` (add `#include "sim/arena.hpp"`).
- [x] Pasture data type (files: src/sim/pasture.hpp, tests/test_pasture.cpp): new header with `#pragma once`, `#include <array>`, `<algorithm>`, `<cmath>`, `"sim/components.hpp"`, `"sim/arena.hpp"`. In `namespace sim`: `inline constexpr int kPastureTiles = 10;`, `inline constexpr float kPastureTileSize = 2.0f;`, `inline constexpr float kGrassCompleteThreshold = 0.01f;`, `inline constexpr float kGrassSeekMinAmount = 0.1f;`. `struct Pasture` with `float capacity{1.0f}; std::array<float, kPastureTiles * kPastureTiles> tiles{};` and a constructor `Pasture() { tiles.fill(1.0f); }`. Inline members (index is `iz * kPastureTiles + ix`): `void reset(float newCapacity)` (capacity = `std::max(newCapacity, 0.001f)`, refill 1.0f), `static int tileCoord(float v)` (`std::clamp(static_cast<int>(std::floor((v + kArenaHalfExtent) / kPastureTileSize)), 0, kPastureTiles - 1)`), `float tileAmount(int ix, int iz) const`, `void setTileAmount(int ix, int iz, float a)` (clamped to 0..1), `float amountAt(float x, float z) const`, `void clear()`, `float totalRemaining() const` (sum of tiles), `float totalUnits() const` (`totalRemaining() * capacity`), `bool depleted() const` (`totalRemaining() <= kGrassCompleteThreshold`). Declare ONLY (defined by later tasks, must not be called yet): `float graze(float x, float z, float units);` as a Pasture member, and free functions `inline Position tileCenter(int ix, int iz)` (DEFINE this inline: `-kArenaHalfExtent + (ix + 0.5f) * kPastureTileSize`, same for z) and `bool findNearestGrass(const Pasture& pasture, const Position& from, float minAmount, Position& outCenter);` (declaration only). Test `TEST_CASE("pasture starts full and maps world coordinates to tiles")`: fresh `totalRemaining() == Approx(100.0f)`; `tileCoord(-10.0f) == 0`, `tileCoord(0.0f) == 5`, `tileCoord(10.0f) == 9`, `tileCoord(-100.0f) == 0`; `setTileAmount(0,0,0.25f)` then `amountAt(-9.0f, -9.0f) == Approx(0.25f)`; `clear()` makes `depleted()` true; `reset(3.0f)` gives `capacity == 3.0f` and `totalUnits() == Approx(300.0f)`; `tileCenter(0,0)` is `{-9,-9}`.
- [x] Implement tile grazing (files: src/sim/pasture.cpp, tests/test_pasture.cpp): create `pasture.cpp` including `"sim/pasture.hpp"`. Define `float Pasture::graze(float x, float z, float units)`: `if (units <= 0.0f) return 0.0f;` `float& a = tiles[tileCoord(z) * kPastureTiles + tileCoord(x)];` `const float taken = std::min(a, units / capacity);` `a -= taken;` return `taken * capacity` (units actually eaten). Test `TEST_CASE("grazing reduces only the tile under the sheep")`: `Pasture p; p.reset(2.0f);` `p.graze(-9.0f, -9.0f, 1.0f)` returns `Approx(1.0f)`, `tileAmount(0,0) == Approx(0.5f)`, `tileAmount(1,0) == Approx(1.0f)`; grazing 10 units from the same tile returns `Approx(1.0f)` (only what was left) and leaves `tileAmount(0,0) == Approx(0.0f)`; a negative amount returns 0.
- [x] Expose the pasture on World (files: src/sim/world.hpp, tests/test_pasture.cpp): `#include "sim/pasture.hpp"`; add private member `Pasture pasture_;` and public inline `const Pasture& pasture() const { return pasture_; }`, `Pasture& pasture() { return pasture_; }`, and `void clearGrass() { pasture_.clear(); grassQuota_ = 0.0f; }` (the second line is temporary while `grassQuota_` still exists). Test `TEST_CASE("world exposes a full pasture and clearGrass finishes the level")`: fresh `sim::World world;` has `pasture().totalRemaining() == Approx(100.0f)`; `world.clearGrass(); world.update(0.1f);` then `world.money()` is greater than before and `world.level() == 2`.
- [x] Migrate old quota tests (files: tests/test_sim.cpp)
  - Find any existing test in `tests/test_sim.cpp` that reaches quota 0 by looping `world.update(...)` or buying many sheep (level payout / level advance tests).
  - Replace that quota-depletion setup with `world.clearGrass();` followed by `world.update(0.1f);`.
  - Update the money assertion if needed so it passes with `sheepCount() == 0` (e.g., `REQUIRE(world.money() >= moneyBefore);` or `REQUIRE(world.money() > 0.0f);`) since `startLevel` currently resets `money_` to starting money, and verify build and tests pass.
- [x] Reset and graze via the pasture (files: src/sim/world.cpp, tests/test_pasture.cpp)
  - In `World::startLevel`, add `pasture_.reset(static_cast<float>(level_));` and set `grassQuota_ = pasture_.totalUnits();` (replacing the old `100 * level` formula).
  - Rewrite `World::graze(float dt)` to iterate `for (entt::entity e : registry_.view<Sheep, Position>())`, read `Sheep` and `Position`, call `pasture_.graze(p.x, p.z, s.grazeSpeed * dt);`, then set `grassQuota_ = pasture_.depleted() ? 0.0f : pasture_.totalUnits();`.
  - Add `TEST_CASE("sheep graze the tile they stand on")`: `sim::World world; world.startLevel(1); world.buySheep(1);`, place sheep at `{-9,-9}`, call `world.setCursor(100.0f, 100.0f);` and `world.update(1.0f);`, then assert `world.pasture().totalRemaining() < 100.0f` and `world.grassQuota() < 100.0f`.
- [x] Derive quota and completion from pasture (files: src/sim/world.hpp, tests/test_pasture.cpp)
  - Update inline `float grassQuota() const { return pasture_.totalUnits(); }` and `bool levelComplete() const { return pasture_.depleted(); }`.
  - Leave `grassQuota_` and `clearGrass()` unchanged for now.
  - Add `TEST_CASE("level completion uses the 0.01 pasture threshold")`: `sim::World world; world.pasture().clear(); world.pasture().setTileAmount(3, 3, 0.005f);` -> `REQUIRE(world.levelComplete());`; then `world.pasture().setTileAmount(3, 3, 0.5f);` -> `REQUIRE_FALSE(world.levelComplete());` and `REQUIRE(world.grassQuota() == Catch::Approx(0.5f));`.
- [x] Stop using grassQuota_ in world.cpp (files: src/sim/world.cpp, tests/test_pasture.cpp)
  - Remove every read and write of `grassQuota_` in `World::startLevel`, `World::graze`, and `World::update`.
  - In `World::update`, replace the `grassQuota_ <= 0.0f` check with `levelComplete()`.
  - Add `TEST_CASE("clearing grass through the pasture pays out once")`: `sim::World world; world.pasture().clear(); const float before = world.money(); world.update(0.1f);` -> assert `world.money() > before` and `world.level() == 2`.
- [x] Remove the grassQuota_ member (files: src/sim/world.hpp, tests/test_pasture.cpp)
  - Delete the `grassQuota_` member variable from `sim::World` and simplify `clearGrass()` to `void clearGrass() { pasture_.clear(); }`.
  - Add `TEST_CASE("grassQuota never goes negative")`: add money with `world.addMoney(1000.0f)`, buy 20 Tier 1 sheep, call `world.update(5.0f)` 10 times asserting `world.grassQuota() >= 0.0f` each step, then call `world.clearGrass()` and assert `world.grassQuota() == Catch::Approx(0.0f)`.
- [x] Fence renderer (files: src/render/arena_draw.hpp, src/render/arena_draw.cpp)
  - Create `src/render/arena_draw.hpp` (`#pragma once`, `#include "sim/pasture.hpp"`) declaring `void drawFence();` and `void drawPastureTiles(const sim::Pasture& pasture);` in `namespace render`.
  - Create `src/render/arena_draw.cpp` (`#include "raylib.h"`, `"render/arena_draw.hpp"`, `"sim/arena.hpp"`) defining ONLY `drawFence()` using `h = sim::kArenaHalfExtent`: draw posts every 2.0 units along all 4 sides with `DrawCube(Vector3{x, 0.5f, z}, 0.2f, 1.0f, 0.2f, Color{110, 75, 40, 255})` and two rails per side at `y = 0.35f` and `y = 0.75f` with `Color{150, 105, 60, 255}` (`2.0f*h` width on +/-z sides, `2.0f*h` depth on +/-x sides).
  - Leave `drawPastureTiles` declared only (defined in the next task) and verify the build passes.
- [x] Pasture tile renderer (files: src/render/arena_draw.cpp, src/render/arena_draw.hpp)
  - In an anonymous namespace in `arena_draw.cpp`, add `Color grassColor(float amount)` linearly blending per RGB channel (`amount` clamped to `0..1`) from tan `{196, 164, 110}` at `0.0` to green `{64, 160, 64}` at `1.0` with alpha `255`.
  - Define `void drawPastureTiles(const sim::Pasture& pasture)` iterating `iz` and `ix` in `[0, sim::kPastureTiles)`: compute `const sim::Position c = sim::tileCenter(ix, iz);` and call `DrawCube(Vector3{c.x, -0.05f, c.z}, sim::kPastureTileSize - 0.06f, 0.1f, sim::kPastureTileSize - 0.06f, grassColor(pasture.tileAmount(ix, iz)));`.
- [x] Wire arena drawing into the frame (files: src/render/renderer.cpp)
  - Add `#include "render/arena_draw.hpp"` to `src/render/renderer.cpp`.
  - In `Renderer::drawFrame`, immediately after `BeginMode3D(camera);` and before drawing sheep or wolves, call `render::drawPastureTiles(world.pasture());` then `render::drawFence();`.
  - Verify with `xvfb-run -a ./build/sheep_herder --headless-frames=3`

## Phase 5B - Grass-seeking steering
- [x] Nearest grass query (files: src/sim/pasture.cpp, tests/test_pasture.cpp)
  - Define `bool findNearestGrass(const Pasture& pasture, const Position& from, float minAmount, Position& outCenter)` in `namespace sim`.
  - Loop over `iz` and `ix` in `[0, kPastureTiles)`, skip tiles where `tileAmount(ix, iz) <= minAmount`, compute squared distance from `from` to `tileCenter(ix, iz)`, and track the closest tile center; return `false` without modifying `outCenter` if none qualifies, else set `outCenter` and return `true`.
  - Add `TEST_CASE("findNearestGrass skips depleted and sparse tiles")`: clear `Pasture p`, set `(8,8)=1.0f`, `(1,1)=0.05f`, `(5,5)=0.5f`, query from `{0,0}` with `kGrassSeekMinAmount` -> returns `true` and `tileCenter(5,5)`; after `p.clear()` returns `false`.
- [x] Seek direction helper (files: src/sim/steering.hpp, tests/test_steering.cpp)
  - Create `src/sim/steering.hpp` (`#pragma once`, same entt include as `wolf_ai.hpp`, `"sim/components.hpp"`, `"sim/pasture.hpp"`, `<cmath>`) with constants `kGrassSeekWeight = 1.5f`, `kGrassArriveRadius = 0.3f`, `kSteeringFleeRadius = 5.0f` in `namespace sim`.
  - Define inline `Velocity grassSeekDirection(const Pasture& pasture, const Position& from)`: call `findNearestGrass(pasture, from, kGrassSeekMinAmount, target)`, return `Velocity{}` if none or distance `<= kGrassArriveRadius`, else return the normalized vector toward `target`; declare ONLY `void applyGrassSeek(entt::registry& registry, const Pasture& pasture, const Position& cursor, float dt);`.
  - Add `TEST_CASE("grassSeekDirection points to the nearest grassy tile")`: pasture with only `(8,8)=1.0f` from `{0,0}` yields `x > 0`, `z > 0`, length `Approx(1.0f)`; cleared pasture yields `{0,0}`; within `0.3` of a full tile center yields `{0,0}`.
- [x] Flee damping (files: src/sim/steering.hpp, tests/test_steering.cpp)
  - Add inline `float fleeDamping(const Position& sheep, const Position& cursor)` returning `std::clamp(dist / kSteeringFleeRadius, 0.0f, 1.0f)` where `dist` is Euclidean distance between `sheep` and `cursor` (add `#include <algorithm>`).
  - Add `TEST_CASE("fleeDamping fades grass seeking near the cursor")`: assert `0.0f` when sheep is at cursor, `Approx(0.5f)` at `2.5` units away, and `Approx(1.0f)` at `20` units away.
- [x] Apply grass seeking to Velocity (files: src/sim/steering.cpp, tests/test_steering.cpp)
  - Create `src/sim/steering.cpp` including `"sim/steering.hpp"` and define `void applyGrassSeek(entt::registry& registry, const Pasture& pasture, const Position& cursor, float dt)`.
  - For each entity in `registry.view<Sheep, Position, Velocity>()`, compute `dir = grassSeekDirection(pasture, pos)` and `w = kGrassSeekWeight * fleeDamping(pos, cursor)`, then add `dir.x * w * dt` to `vel.x` and `dir.z * w * dt` to `vel.z`.
  - Add `TEST_CASE("applyGrassSeek accelerates sheep toward grass and not when cursor is on top")`: test positive `vel.x` and `vel.z` when cursor is at `{100,100}`, and `Approx(0.0f)` velocity in a second `SECTION` when cursor is at the sheep's position.
- [x] Wire seeking into World::update (files: src/sim/world.cpp, tests/test_sim.cpp)
  - Add `#include "sim/steering.hpp"` in `src/sim/world.cpp` and call `applyGrassSeek(registry_, pasture_, cursor_, dt);` immediately before the velocity-integrating movement call (`flock(dt)` or `flee(dt)`), without altering existing max-speed clamps.
  - Add `TEST_CASE("sheep drift toward the only remaining grass")` in `tests/test_sim.cpp`: buy 1 sheep at `{-8,-8}`, clear pasture and set `(8,8)=1.0f`, set cursor to `{-100,-100}`, run `world.update(0.1f)` 60 times, and assert distance to `sim::tileCenter(8,8)` decreased.
  - If any pre-existing flock/flee test regresses due to grass drift, call `world.pasture().clear();` at the start of that test only.

## Phase 5C - Game state machine, HUD, and dev hotkeys
- [x] GameState enum and pure transition (files: src/sim/game_state.hpp, tests/test_game_state.cpp)
  - Create `src/sim/game_state.hpp` (`#pragma once`) in `namespace sim` with `enum class GameState { TitleScreen, LevelIntro, Playing, LevelComplete, GameOver };`, `inline constexpr float kLevelIntroSeconds = 2.0f;`, inline `GameState nextStateOnConfirm(GameState s)` (`TitleScreen->LevelIntro`, `LevelIntro->Playing`, `Playing->Playing`, `LevelComplete->LevelIntro`, `GameOver->TitleScreen`), and inline `const char* gameStateName(GameState s)`.
  - Add `TEST_CASE("confirm advances the game state machine")` in `tests/test_game_state.cpp` verifying all 5 transitions and `std::string(sim::gameStateName(sim::GameState::Playing)) == "Playing"`.
- [x] World state members (files: src/sim/world.hpp, tests/test_game_state.cpp)
  - Add `#include "sim/game_state.hpp"` to `src/sim/world.hpp`, private members `GameState state_{GameState::Playing}; float introTimer_{0.0f}; bool hadSheep_{false};`, and public inline getters `state()`, `introTimer()`, `hadSheepThisLevel()`, plus `void showTitle() { state_ = GameState::TitleScreen; }`.
  - Add `TEST_CASE("world defaults to Playing and can show the title")` checking default `Playing`, `hadSheepThisLevel() == false`, and `TitleScreen` after `showTitle()`.
- [x] Gate the simulation by state (files: src/sim/world.cpp, tests/test_game_state.cpp)
  - In `World::update(float dt)`, immediately after `if (dt <= 0.0f) return;`, add `if (state_ == GameState::LevelIntro) { introTimer_ -= dt; if (introTimer_ <= 0.0f) state_ = GameState::Playing; return; }` and `if (state_ != GameState::Playing) return;`.
  - Add `TEST_CASE("simulation is paused outside Playing")`: place a sheep at `{-9,-9}` with cursor at `{-9.5f,-9.5f}`, call `showTitle()`, run `world.update(1.0f)`, and assert sheep position and `pasture().totalRemaining()` are unchanged.
- [x] World::confirm and restart (files: src/sim/world.hpp, tests/test_game_state.cpp)
  - Define `inline constexpr float kStartingMoney = 10.0f;` (matching `money_`'s current default literal) in `namespace sim` and initialize `money_{kStartingMoney}`.
  - Add public inline `void resetRun() { money_ = kStartingMoney; startLevel(1); }` and `void confirm()` handling `TitleScreen` (`resetRun(); state_ = GameState::LevelIntro; introTimer_ = kLevelIntroSeconds;`), `LevelIntro` (`state_ = GameState::Playing;`), `Playing` (no-op), `LevelComplete` (`startLevel(level_ + 1); state_ = GameState::LevelIntro; introTimer_ = kLevelIntroSeconds;`), and `GameOver` (`state_ = GameState::TitleScreen;`).
  - Add `TEST_CASE("confirm walks Title -> LevelIntro -> Playing")` testing timer countdown, `confirm()` skip during `LevelIntro`, and no-op during `Playing`.
- [x] Update pasture payout tests for LevelComplete pause (files: tests/test_pasture.cpp)
  - In `tests/test_pasture.cpp`, update the two existing tests (`"world exposes a full pasture and clearGrass finishes the level"` and `"clearing grass through the pasture pays out once"`) to call `world.confirm();` after `world.update(0.1f);` before asserting `world.level() == 2` (so both tests pass both before and after `LevelComplete` pauses level advancement).
- [x] LevelComplete pause (files: src/sim/world.cpp, tests/test_sim.cpp)
  - In `World::update`, keep the level completion payout (`money_ += payout`, `lastPayout_`, and `bannerTimer_` handling) when `levelComplete()` triggers, but replace the immediate `startLevel(level_ + 1);` call with `state_ = GameState::LevelComplete; return;`.
  - Update the payout test in `tests/test_sim.cpp` to assert `world.state() == sim::GameState::LevelComplete`, `world.level() == 1`, unchanged money on a second `world.update(1.0f)`, and `level() == 2` + `state() == sim::GameState::LevelIntro` after `world.confirm()`.
- [x] GameOver detection (files: src/sim/world.cpp, tests/test_game_state.cpp)
  - Set `hadSheep_ = false;` inside `World::startLevel`.
  - In `World::update`, immediately after the level-complete check, add `if (sheepCount() > 0) { hadSheep_ = true; } else if (hadSheep_) { state_ = GameState::GameOver; return; }`.
  - Add `TEST_CASE("losing every sheep ends the game")` testing `GameOver` when all bought sheep are destroyed (collecting entities in a `std::vector` before destroying), transition to `TitleScreen` on `confirm()`, and a `SECTION` confirming a fresh world with 0 sheep stays `Playing`.
- [x] Gated buy and dev helpers (files: src/sim/world.hpp, tests/test_game_state.cpp)
  - Add public inline `bool tryBuySheep() { if (state_ != GameState::Playing || !canBuySheep()) return false; buySheep(1); return true; }` and `void devJumpToLevel(int level) { startLevel(level); state_ = GameState::Playing; addMoney(static_cast<float>(config_.sheepPrice)); buySheep(1); }` (do not call `spawnWolves()` again).
  - Add `TEST_CASE("tryBuySheep only works while Playing and affordable")` and `TEST_CASE("devJumpToLevel(3) starts level 3 with a wolf and one sheep")`.
- [x] Renderer input queries (files: src/render/renderer.hpp, src/render/renderer.cpp)
  - Declare public `bool confirmPressed() const;` and `bool buyPressed() const;` on `Renderer` (no raylib types in `renderer.hpp`).
  - In the anonymous namespace of `renderer.cpp`, define `Rectangle buyButtonRect(int screenWidth)` returning `Rectangle{static_cast<float>(screenWidth) - 190.0f, 12.0f, 178.0f, 40.0f}`.
  - Define `confirmPressed()` (`IsKeyPressed(KEY_SPACE) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !CheckCollisionPointRec(GetMousePosition(), buyButtonRect(width_)))`) and `buyPressed()` (`IsKeyPressed(KEY_B) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), buyButtonRect(width_)))`).
- [x] Renderer dev hotkey queries (files: src/render/renderer.hpp, src/render/renderer.cpp)
  - In `src/render/renderer.hpp`, add `struct DevInput { bool addMoney{false}; bool clearGrass{false}; bool jumpToLevel3{false}; };` in `namespace render` and public `DevInput devInput() const;` on `Renderer`.
  - Define `Renderer::devInput()` in `src/render/renderer.cpp` reading `IsKeyPressed(KEY_F1)`, `IsKeyPressed(KEY_F2)`, and `IsKeyPressed(KEY_F3)`.
- [x] Buy button and hotkey hints in HUD (files: src/render/renderer.cpp)
  - In `Renderer::drawHud`, when `world.state() == sim::GameState::Playing`, draw the buy button using `buyButtonRect(width_)` with fill `world.canBuySheep() ? Color{70, 160, 70, 255} : Color{150, 150, 150, 255}`, border `DrawRectangleLinesEx(..., 2.0f, DARKGRAY)`, and label `DrawText("Buy Sheep [B]", x + 12, y + 11, 18, WHITE)`.
  - At `y = height_ - 28` while `Playing`, draw `DrawText("F1 +$50   F2 clear grass   F3 level 3", 12, y, 16, GRAY)`.
- [x] State overlays (files: src/render/renderer.hpp, src/render/renderer.cpp)
  - Declare private `void drawStateOverlay(const sim::World& world) const;` on `Renderer` and call it at the end of `drawHud`, removing the old `bannerTimer()` banner drawing code from `drawHud`.
  - When `world.state() != sim::GameState::Playing`, draw `DrawRectangle(0, 0, width_, height_, Fade(BLACK, 0.5f));` and horizontally centered text (`MeasureText`) at `y = height_/3`, `height_/3 + 60`, `height_/3 + 110` for `TitleScreen`, `LevelIntro` (including `Beware: %d wolf(s)` when `wolfCount() > 0`), `LevelComplete`, and `GameOver`.
- [x] Main loop game flow (files: src/main.cpp)
  - Replace `world.startLevel(1); world.buySheep(1);` at startup with `world.showTitle();`, except when `headlessFrames >= 0` (smoke mode), where startup calls `world.confirm(); world.confirm(); world.tryBuySheep();` so smoke runs render `Playing`.
  - In the frame loop next to the cursor update, add `if (renderer.confirmPressed()) world.confirm(); if (renderer.buyPressed()) world.tryBuySheep();` and verify with `xvfb-run -a ./build/sheep_herder --headless-frames=3`.
- [x] Main loop dev hotkeys (files: src/main.cpp)
  - In the frame loop before `world.update(dt)`, read `const render::DevInput dev = renderer.devInput();` and handle `addMoney` (`world.addMoney(50.0f)`), `clearGrass` (`world.clearGrass()`), and `jumpToLevel3` (`world.devJumpToLevel(3)`).
  - Verify with `xvfb-run -a ./build/sheep_herder --headless-frames=3`.
- [x] Milestone 2 verification (files: CMakeLists.txt)
  - Run `cmake --build build -j12 && ctest --test-dir build --output-on-failure`, `xvfb-run -a ./build/sheep_herder --headless-frames=3`, `xvfb-run -a ./build/sheep_herder --headless-frames=300`, and `emcmake cmake -B build-web -G Ninja && cmake --build build-web` to confirm all native, headless, and WebAssembly targets pass cleanly without modifying `PLAN.md`.

## Milestone 3 - Persistent Flock, UI Contract, View Split, and Tuning

## Phase 6A - Persistent flock inventory and segfault fix
- [x] Add max tier constant (files: src/sim/components.hpp, tests/test_inventory.cpp)
  - In `components.hpp` add `#include <array>`, `inline constexpr int kMaxSheepTier = 24;` and `using FlockCounts = std::array<int, kMaxSheepTier + 1>;` (index = tier, index 0 unused) in `namespace sim`.
  - New test file including `<catch2/catch_test_macros.hpp>`, `<catch2/catch_approx.hpp>` and `"sim/components.hpp"`.
  - `TEST_CASE("flock counts are indexed by tier")`: `sim::FlockCounts c{};` then `REQUIRE(c.size() == 25u); REQUIRE(c[sim::kMaxSheepTier] == 0);`.
- [x] Add flock inventory helpers (files: src/sim/flock_inventory.hpp, tests/test_inventory.cpp)
  - New header: `#pragma once`, `<algorithm>`, `<entt/entt.hpp>`, `"sim/components.hpp"`, all in `namespace sim`.
  - `struct FlockLedger { FlockCounts* counts{nullptr}; };`
  - `inline float grazeSpeedForTier(int tier)`: `return static_cast<float>(1u << (std::clamp(tier, 1, kMaxSheepTier) - 1));`
  - `inline entt::entity spawnSheepEntity(entt::registry& registry, int tier, const Position& pos)`: create, emplace `Sheep{tier, grazeSpeedForTier(tier)}`, `Position{pos}` and `Velocity{}`, return the entity.
  - `inline void spawnFlock(entt::registry& registry, const FlockCounts& counts)`: `int n = 0;` loop tiers 1..kMaxSheepTier and each of `counts[tier]` sheep, spawning at `Position{-4.5f + static_cast<float>(n % 10), -4.5f + static_cast<float>((n / 10) % 10)}`, then `++n`.
  - `TEST_CASE("spawnFlock recreates every tier in formation")`: raw registry, `counts[1] = 2; counts[3] = 1;`, expect 3 sheep, the tier-3 sheep has `grazeSpeed == Approx(4.0f)`, and no two sheep share a position.
- [x] Add header-only boids systems (files: src/sim/boids.hpp, tests/test_boids.cpp)
  - New header: `#pragma once`, `<cmath>`, `<vector>`, `<entt/entt.hpp>`, `"sim/components.hpp"`. Define `inline void applyFlee(entt::registry& registry)` and `inline void applyFlock(entt::registry& registry, float dt)` in `namespace sim`. These reproduce `World::flee` and `World::flock` exactly.
  - `applyFlee`: take the first `Player` entity's position (return if none). For each `Sheep, Position, Velocity` with `d = sheep - player` and `0 < distSq < 5*5`: `inv = 1/sqrt(distSq)`, `vel.x += 3.0f * d.x * inv * inv`, same for z.
  - `applyFlock`: collect `Sheep, Position, Velocity` entities into a vector. For each `e`, over all `other != e`, with `d = pos - otherPos`: if `0 < distSq < 1.5*1.5` add `d / distSq` to separation; if `distSq < 3*3` add other velocity to alignment; if `distSq < 4*4` add other position to cohesion. Count each separately.
  - Then on `e`'s `Velocity& vel`, in this order and only when that count > 0: `vel += 2.0f * separation / count`; `vel += 1.0f * (avgVelocity - vel)`; `vel += 1.0f * (center - pos)`. Finally `pos += vel * dt`.
  - `TEST_CASE("applyFlee pushes sheep away from the player")`: sheep at `{0,0}`, Player with Position `{1,0}`, expect `vel.x == Approx(-3.0f)`.
  - `TEST_CASE("applyFlock integrates a lone sheep")`: velocity `{1,0}`, `applyFlock(reg, 0.5f)`, expect `pos.x == Approx(0.5f)`.
- [x] Delegate flee and flock to boids (files: src/sim/world.cpp, tests/test_boids.cpp)
  - Include `"sim/boids.hpp"`. Replace the body of `World::flee` with `applyFlee(registry_); (void)dt;` and the body of `World::flock` with `applyFlock(registry_, dt);`. Keep both declarations in `world.hpp`. This brings `world.cpp` under 250 lines.
  - `TEST_CASE("world update still flees sheep from the cursor")` (include `"sim/world.hpp"`): fresh world, `buySheep(1)`, `setCursor(1.0f, 0.0f)`, `update(0.1f)`, expect the sheep's `pos.x < 0.0f`.
- [x] Fund sim tests explicitly (files: tests/test_sim.cpp)
  - Do not rely on `startLevel` granting $50. In every test that buys more than 2 sheep without already calling `addMoney`, add `world.addMoney(50.0f);` right after `startLevel(1)`.
  - In `"Merging does not trigger a level payout"` the `addMoney` must come before `moneyBefore` is read.
- [x] Fund other tests explicitly (files: tests/test_game_state.cpp, tests/test_pasture.cpp)
  - Wherever a test buys sheep or asserts affordability based on $50, call `world.addMoney(50.0f);` first, or adjust the assertion to use a locally read `world.money()`.
  - Every assertion must hold both with and without `startLevel` overwriting money.
- [x] Add persistent inventory to World (files: src/sim/world.hpp, tests/test_inventory.cpp)
  - Add private `FlockCounts flockByTier_{};` and public `const FlockCounts& flockByTier() const { return flockByTier_; }`.
  - Change `resetRun()` to `money_ = kStartingMoney; flockByTier_.fill(0); startLevel(1);`.
  - `TEST_CASE("resetRun clears the flock inventory")`: fresh world, `resetRun()`, every element of `flockByTier()` is 0 and `money() == Approx(sim::kStartingMoney)` is NOT asserted yet.
- [x] Sync inventory on buy and merge (files: src/sim/world.cpp, tests/test_inventory.cpp)
  - Include `"sim/flock_inventory.hpp"`. Delete the anonymous-namespace `grazeSpeedForTier` and `kBaseGrazeSpeed` (they would clash with the header).
  - `buySheep`: also return when `tier > kMaxSheepTier`; create with `spawnSheepEntity(registry_, tier, Position{});` and `++flockByTier_[tier];`.
  - `resolveMerges`: loop `tier < kMaxSheepTier`; after destroying victims set `flockByTier_[tier] = std::max(0, flockByTier_[tier] - kMergeThreshold);`, spawn the survivor with `spawnSheepEntity`, then `++flockByTier_[tier + 1];`.
  - `TEST_CASE("inventory follows buys and merges")`: world, `startLevel(1)`, `addMoney(50.0f)`, buy 10 Tier 1, `update(0.001f)`, expect `flockByTier()[1] == 0` and `flockByTier()[2] == 1`.
- [x] Remove eaten sheep from the ledger (files: src/sim/wolf_ai.cpp, tests/test_inventory.cpp)
  - Include `"sim/flock_inventory.hpp"`. In `resolveWolfCatches`, before `registry.destroy(target)`: `if (auto* ledger = registry.ctx().find<FlockLedger>(); ledger && ledger->counts)` decrement `(*ledger->counts)[tier]` when it is > 0, where `tier` comes from the target's `Sheep`.
  - `TEST_CASE("wolf catch updates the flock ledger")`: raw registry, `FlockCounts c{}; c[2] = 1;`, `reg.ctx().emplace<sim::FlockLedger>(sim::FlockLedger{&c});`, wolf and tier-2 sheep both at `{0,0}`, call `resolveWolfCatches`, expect `c[2] == 0`.
- [x] Attach the ledger in World::update (files: src/sim/world.cpp, tests/test_inventory.cpp)
  - Immediately before `updateWolves(registry_, dt);` add `registry_.ctx().insert_or_assign(FlockLedger{&flockByTier_});` (refreshed every frame so the pointer never goes stale).
  - `TEST_CASE("world wolf catch removes sheep from inventory")`: world, `startLevel(1)`, `buySheep(1)`, `setCursor(100.0f, 100.0f)`, create a `Wolf` entity with `Position{0,0}`, `update(0.001f)`, expect `flockByTier()[1] == 0`.
- [x] Fix startLevel and carry over the flock (files: src/sim/world.cpp, tests/test_sim.cpp)
  - In `World::startLevel` replace the `registry_.destroy(storage begin, end)` call with `registry_.clear();` (destroying while iterating the entity storage double-destroys and segfaults).
  - Delete `money_ = 50.0f;`. Money is set only by the member initializer and `resetRun()`.
  - After `spawnWolves();` call `spawnFlock(registry_, flockByTier_);`.
  - `TEST_CASE("merged flock survives devJumpToLevel and merges again")`: `startLevel(1)`, `addMoney(500.0f)`, buy 10 Tier 1, `update(0.001f)`, `devJumpToLevel(3)`, buy 10 more Tier 1, `update(0.001f)`, expect `sheepCountOfTier(2) == 2` and `sheepCountOfTier(1) == 1` (the dev jump buys one extra).
  - `TEST_CASE("money and flock carry over until resetRun")`: `startLevel(1)`, `addMoney(100.0f)`, buy 10, `update(0.001f)`, `clearGrass()`, `update(0.1f)`, save `money()`, `confirm()`; expect `level() == 2`, same money and `sheepCountOfTier(2) == 1`. Then `resetRun()`; expect `money() == Approx(sim::kStartingMoney)`, `sheepCount() == 0` and `flockByTier()[2] == 0`.

## Phase 6B - ViewModel and command boundary
- [x] Define UI contract PODs (files: src/sim/ui_contract.hpp, tests/test_ui_contract.cpp)
  - New header: `#pragma once`, `"sim/components.hpp"`, `"sim/game_state.hpp"`. It must NOT include `world.hpp`.
  - `struct UiSnapshot { GameState state{GameState::Playing}; int level{1}; float money{0}; float lastPayout{0}; float grassRemaining{0}; float grassCapacity{0}; int sheepCount{0}; int wolfCount{0}; bool canBuySheep{false}; int sheepPrice{0}; FlockCounts tierCounts{}; };`
  - `struct UiCommand { enum class Type { Confirm, BuySheep, SetPointerWorld, DevAddMoney, DevClearGrass, DevJumpLevel, SetTuning }; Type type{Type::Confirm}; float x{0}; float z{0}; float value{0}; int intValue{0}; };`
  - `intValue` is the level for `DevJumpLevel` and the tuning key for `SetTuning`; `value` is the money or tuning value.
  - `TEST_CASE("ui contract defaults are inert")`: check default `Type::Confirm`, `level == 1` and all `tierCounts` zero.
- [x] Add World::snapshot (files: src/sim/world.hpp, tests/test_ui_contract.cpp)
  - Include `"sim/ui_contract.hpp"`. Add private `float lastPayout_{0.0f};`, public `float lastPayout() const`, and set `lastPayout_ = 0.0f;` in `resetRun()`.
  - Define inline `UiSnapshot snapshot() const` filling every field: `grassRemaining = pasture_.totalUnits()`, `grassCapacity = pasture_.capacity * kPastureTiles * kPastureTiles`, `sheepPrice = config_.sheepPrice`, `tierCounts[t] = static_cast<int>(sheepCountOfTier(t))` for t in 1..kMaxSheepTier.
  - `TEST_CASE("snapshot mirrors world state")`: `resetRun()`, `buySheep(1)`, check money, level 1, `sheepCount == 1`, `tierCounts[1] == 1`, `grassCapacity == Approx(100.0f)`.
- [x] Add World::dispatch (files: src/sim/world.hpp, tests/test_ui_contract.cpp)
  - Define inline `void dispatch(const UiCommand& c)` as a `switch`: `Confirm` -> `confirm()`; `BuySheep` -> `tryBuySheep()`; `SetPointerWorld` -> `setCursor(c.x, c.z)`; `DevAddMoney` -> `addMoney(c.value)`; `DevClearGrass` -> `clearGrass()`; `DevJumpLevel` -> `devJumpToLevel(std::max(1, c.intValue))`; `SetTuning` -> `break` (wired in Phase 6D). Include `<algorithm>`.
  - `TEST_CASE("dispatch drives the world headlessly")`: `showTitle()`, Confirm twice -> `Playing`; BuySheep -> 1 sheep; SetPointerWorld `{2,3}` -> `cursorPosition()` matches; DevJumpLevel 3 -> `level() == 3`.
- [x] Record the last payout (files: src/sim/world.cpp, tests/test_ui_contract.cpp)
  - In the level-complete branch of `World::update`: `lastPayout_ = config_.payout * static_cast<float>(level_); addMoney(lastPayout_);`.
  - `TEST_CASE("snapshot reports the last payout")`: `resetRun()`, `clearGrass()`, `update(0.1f)`, expect `snapshot().lastPayout == Approx(10.0f)`.

## Phase 6C - Modular views and split entry points
- [x] Declare the raylib world renderer (files: src/view_raylib/world_renderer.hpp)
  - `#pragma once`, `"sim/world.hpp"`, no raylib types. In `namespace view_raylib` declare `void drawWorld(const sim::World& world);` and `sim::Position cursorGroundPosition();`.
- [x] Add view library with world renderer (files: src/view_raylib/world_renderer.cpp, CMakeLists.txt)
  - Port from `src/render/renderer.cpp` and `src/render/arena_draw.cpp`: camera (position {12,12,12}, target {0,0,0}, up {0,1,0}, fovy 30, orthographic), pasture tiles, fence, sheep, wolves, player marker and ground raycast with `GetScreenToWorldRay`. Keep under 250 lines.
  - `drawWorld` runs `BeginMode3D`, tiles, fence, `DrawGrid(20, 1.0f)`, actors, `EndMode3D`. It never calls `BeginDrawing`.
  - CMake: glob `src/view_raylib/*.cpp` with `CONFIGURE_DEPENDS` into `add_library(sheep_view_raylib STATIC ...)`, link it `PUBLIC sheep_sim raylib`. Keep the existing `sheep_herder` target unchanged. `test_sim` keeps linking only `sheep_sim` and Catch2.
- [x] Declare the native UI (files: src/view_raylib/native_ui.hpp)
  - `#pragma once`, `<vector>`, `"sim/ui_contract.hpp"`, no raylib types. In `namespace view_raylib` declare `std::vector<sim::UiCommand> pollCommands(const sim::UiSnapshot& snap);`, `void drawHud(const sim::UiSnapshot& snap);` and `void shutdownNativeUi();`.
- [x] Implement native HUD and input (files: src/view_raylib/native_ui.cpp)
  - Port HUD text, tier list, buy button, hotkey hints and state overlays from `src/render/renderer.cpp`, reading only `snap` and `GetScreenWidth()`/`GetScreenHeight()`.
  - `pollCommands`: Space, or left click outside the buy button -> `Confirm`; B or click on the button -> `BuySheep`; F1 -> `DevAddMoney` (value 50); F2 -> `DevClearGrass`; F3 -> `DevJumpLevel` (intValue 3).
  - `shutdownNativeUi` is an empty function for now.
- [x] Switch to main_native and retire src/render (files: src/main_native.cpp, CMakeLists.txt)
  - `main_native.cpp`: keep `--headless-frames=N` parsing and the smoke startup from `main.cpp`. `InitWindow(1280, 720, "Isometric Sheep Herder")`, return 1 if `!IsWindowReady()`, `SetTargetFPS(60)`.
  - Each frame: dispatch `SetPointerWorld` from `cursorGroundPosition()`; dispatch each of `pollCommands(world.snapshot())`; `world.update(1.0f / 60.0f)`; `BeginDrawing`, `ClearBackground(RAYWHITE)`, `drawWorld`, `drawHud(world.snapshot())`, `EndDrawing`. After the loop call `shutdownNativeUi()` then `CloseWindow()`.
  - CMake: `sheep_herder` = `src/main_native.cpp` linked to `sheep_sim sheep_view_raylib`; remove the `RENDER_SOURCES` glob. Keep the Emscripten options.
  - In the same commit run `git rm -r src/render src/main.cpp`.
  - Verify with build + ctest and `xvfb-run -a ./build/sheep_herder --headless-frames=3`.
- [x] Add sim-only headless executable (files: src/main_headless.cpp, CMakeLists.txt)
  - Includes only `"sim/world.hpp"` and the standard library. Parse `--headless-frames=N` (default 600), `confirm()` twice from `showTitle()`, `tryBuySheep()`, call `update(1.0f / 60.0f)` N times, return 0.
  - CMake, inside `if(NOT EMSCRIPTEN)`: `add_executable(sheep_headless src/main_headless.cpp)`, link ONLY `sheep_sim`, and `add_test(NAME headless_smoke COMMAND sheep_headless --headless-frames=3)` after `enable_testing()`.
- [x] Create the responsive web HUD shell (files: src/view_web/index.html)
  - Emscripten shell with `<meta name="viewport" content="width=device-width, initial-scale=1">`, `<canvas id="canvas">` filling the viewport, the `Module = { canvas: ... }` setup and the `{{{ SCRIPT }}}` placeholder.
  - Overlay elements with ids `hud-level`, `hud-money`, `hud-grass`, `hud-tiers`, `overlay`, `btn-confirm`, `btn-buy`. Buttons are at least 48px tall; use flexbox and a `max-width: 600px` media query.
  - CSS: `touch-action: none` on the canvas; the HUD container has `pointer-events: none` and its buttons `pointer-events: auto`.
- [x] Add web entry point (files: src/main_web.cpp, CMakeLists.txt)
  - `main_web.cpp` defines a global-scope `sim::World& webWorld()` returning a function-local static. `main` calls `showTitle()`, `InitWindow`, then `emscripten_set_main_loop(frame, 0, 1)`.
  - `frame`: resize with `SetWindowSize` when the canvas CSS size changes (`emscripten_get_element_css_size("#canvas", ...)`), dispatch `SetPointerWorld`, `update(GetFrameTime())`, then `drawWorld` between `BeginDrawing`/`EndDrawing`. Do not draw the native HUD.
  - CMake: `if(EMSCRIPTEN)` builds `sheep_web` (`src/main_web.cpp`, linked to `sheep_view_raylib`, suffix `.html`, `-sUSE_GLFW=3`, `--shell-file` pointing to `src/view_web/index.html`); `else()` builds `sheep_herder`. Remove `-sASYNCIFY` and the minshell fallback.
  - Verify native loop and `emcmake cmake -B build-web -G Ninja && cmake --build build-web`.
- [x] Expose snapshot and commands via embind (files: src/view_web/web_ui_bridge.cpp, CMakeLists.txt)
  - Declare `sim::World& webWorld();`. With `<emscripten/bind.h>`, export `getSnapshot()` returning `emscripten::val` (all `UiSnapshot` fields, `state` as `gameStateName`, `tierCounts` as an array).
  - Export `sendCommand(int type, float value, int intValue)` building a `UiCommand` and calling `webWorld().dispatch`.
  - CMake: add the source to `sheep_web` only and add `target_link_options(sheep_web PRIVATE -lembind)`.
- [x] Wire the HTML HUD to the bridge (files: src/view_web/index.html)
  - In `Module.onRuntimeInitialized`, start a `requestAnimationFrame` loop that reads `Module.getSnapshot()` and updates the ids; show `overlay` with state text when `state !== "Playing"`; set `btn-buy.disabled = !canBuySheep`.
  - `btn-confirm` calls `Module.sendCommand(0, 0, 0)`; `btn-buy` calls `Module.sendCommand(1, 0, 0)`.
  - Verify with the web build.

## Phase 6D - Runtime TuningConfig and Dear ImGui panel
- [x] Define TuningConfig (files: src/sim/tuning.hpp, tests/test_tuning.cpp)
  - Include `<algorithm>`, `<entt/entt.hpp>`, `"sim/wolf_ai.hpp"`, `"sim/steering.hpp"`, `"sim/game_state.hpp"`.
  - `struct TuningConfig` float fields and defaults: separationRadius 1.5, alignmentRadius 3, cohesionRadius 4, separationWeight 2, alignmentWeight 1, cohesionWeight 1, fleeRadius 5, fleeWeight 3, grassSeekWeight/grassArriveRadius/steeringFleeRadius from the `steering.hpp` constants, grassSeekMinAmount from `kGrassSeekMinAmount`, wolfSpeedScale 1, wolfCooldown `kWolfHuntCooldown`, wolfCatchRadius `kWolfCatchRadius`, startingMoney 10, sheepPrice 5, payoutPerLevel 10, mergeThreshold 10, grazeSpeedScale 1, levelIntroSeconds `kLevelIntroSeconds`.
  - `enum class TuningKey : int` with one value per field in that order, ending in `Count`.
  - `inline void setTuning(TuningConfig& t, TuningKey key, float v)`: clamp `v` to `>= 0` (`mergeThreshold >= 2`, `sheepPrice >= 1`), ignore unknown keys.
  - `inline TuningConfig tuningFrom(const entt::registry& r)`: return `*r.ctx().find<TuningConfig>()` if present, else `TuningConfig{}`.
  - `TEST_CASE("setTuning updates and clamps fields")`: set fleeWeight 7 -> 7; mergeThreshold 0 -> 2.
- [x] Hold tuning in World (files: src/sim/world.hpp, tests/test_tuning.cpp)
  - Include `"sim/tuning.hpp"`, add `TuningConfig tuning_{};` and `const TuningConfig& tuning() const`.
  - `dispatch` `SetTuning` -> `setTuning(tuning_, static_cast<TuningKey>(c.intValue), c.value)`.
  - `resetRun` uses `tuning_.startingMoney`; `confirm` uses `tuning_.levelIntroSeconds`; `devJumpToLevel` and `snapshot` use `static_cast<int>(tuning_.sheepPrice)`.
  - `TEST_CASE("SetTuning command changes starting money")`: dispatch startingMoney 99, `resetRun()`, `money() == Approx(99.0f)`.
- [x] Apply economy tuning (files: src/sim/world.cpp, tests/test_tuning.cpp)
  - At the start of the Playing part of `update`: `registry_.ctx().insert_or_assign(TuningConfig{tuning_});`.
  - `canBuySheep`/`buySheep` use `static_cast<int>(tuning_.sheepPrice)`; payout is `tuning_.payoutPerLevel * level_ * level_` (same value as today's default); `resolveMerges` uses `static_cast<int>(tuning_.mergeThreshold)` in place of `kMergeThreshold` (delete that constant); `graze` multiplies by `tuning_.grazeSpeedScale`.
  - `TEST_CASE("merge threshold is tunable")`: dispatch mergeThreshold 2, `resetRun()`, `addMoney(10.0f)`, buy 2 in `Playing`, `update(0.001f)`, `sheepCountOfTier(2) == 1`.
- [x] Apply boids tuning (files: src/sim/boids.hpp, tests/test_tuning.cpp)
  - Include `"sim/tuning.hpp"`; at the top of `applyFlee` and `applyFlock` do `const TuningConfig t = tuningFrom(registry);` and replace every radius and weight literal with its field.
  - `TEST_CASE("flee weight is tunable")`: raw registry with ctx `TuningConfig` fleeWeight 6, sheep `{0,0}`, player `{1,0}`, `vel.x == Approx(-6.0f)`.
- [x] Apply steering tuning (files: src/sim/steering.cpp, tests/test_tuning.cpp)
  - Include `"sim/tuning.hpp"`. In `applyGrassSeek` use `t = tuningFrom(registry)`: call `findNearestGrass` with `t.grassSeekMinAmount`, skip when distance `<= t.grassArriveRadius`, normalize, and weight by `t.grassSeekWeight * std::clamp(cursorDist / std::max(t.steeringFleeRadius, 0.001f), 0.0f, 1.0f) * dt`.
  - `TEST_CASE("zero grass seek weight stops seeking")`: ctx weight 0, sheep `{0,0}`, cursor `{100,100}`, velocity stays `{0,0}`.
- [x] Apply wolf tuning (files: src/sim/wolf_ai.cpp, tests/test_tuning.cpp)
  - Include `"sim/tuning.hpp"`. Chase step uses `wolf.speed * t.wolfSpeedScale * dt`; catch uses `t.wolfCatchRadius` and `t.wolfCooldown`.
  - `TEST_CASE("wolf speed scale is tunable")`: ctx scale 2, wolf `{0,0}`, sheep `{10,0}`, `chaseNearestSheep(reg, 1.0f)`, wolf `x == Approx(6.0f)`.
- [x] Fetch Dear ImGui and rlImGui (files: CMakeLists.txt)
  - `FetchContent_Declare` imgui (`https://github.com/ocornut/imgui.git`, `v1.92.7`) and rlImGui (`https://github.com/raylib-extras/rlImGui.git`, tag `Raylib_5_5`), then `FetchContent_MakeAvailable`.
  - `add_library(imgui_rl STATIC ...)` with `imgui.cpp`, `imgui_draw.cpp`, `imgui_tables.cpp`, `imgui_widgets.cpp` and `rlImGui.cpp`; public includes both source dirs; `target_compile_definitions(imgui_rl PUBLIC NO_FONT_AWESOME)`; link `raylib`.
  - Link `sheep_view_raylib PRIVATE imgui_rl`. Verify native and web builds.
- [x] Add F4 ImGui tuning panel (files: src/view_raylib/tuning_panel.hpp, src/view_raylib/tuning_panel.cpp)
  - Create `src/view_raylib/tuning_panel.hpp` (`#pragma once`, `<vector>`, `"sim/ui_contract.hpp"`, no raylib/imgui headers) declaring in `namespace view_raylib`: `void drawTuningPanel();`, `void drainTuningCommands(std::vector<sim::UiCommand>& out);`, `bool tuningCapturesMouse();`, and `void shutdownTuningPanel();`.
  - In `tuning_panel.cpp`, include `"view_raylib/tuning_panel.hpp"`, `"raylib.h"`, `"imgui.h"`, `"rlImGui.h"`, and `"sim/tuning.hpp"`. Toggle a file-local `bool visible` when `IsKeyPressed(KEY_F4)` is true.
  - Call `rlImGuiSetup(true)` lazily inside `drawTuningPanel()` on first draw; when `visible`, render a `"Tuning"` ImGui window between `rlImGuiBegin()` and `rlImGuiEnd()` with one `ImGui::SliderFloat` per `TuningKey` editing a file-local `sim::TuningConfig`, pushing `UiCommand{UiCommand::Type::SetTuning, 0.0f, 0.0f, val, key}` onto a file-local queue whenever a slider changes.
  - `drainTuningCommands` appends queued commands to `out` and clears the queue; `tuningCapturesMouse` returns `isSetup && ImGui::GetIO().WantCaptureMouse`; `shutdownTuningPanel` calls `rlImGuiShutdown()` only if set up. Keep under 250 lines.
- [x] Wire tuning panel into native_ui (files: src/view_raylib/native_ui.cpp)
  - Include `"view_raylib/tuning_panel.hpp"` in `src/view_raylib/native_ui.cpp`.
  - In `pollCommands`, skip mouse-click handling when `tuningCapturesMouse()` is true, and call `drainTuningCommands(commands);` before returning `commands`.
  - Call `drawTuningPanel();` at the end of `drawHud` and `shutdownTuningPanel();` inside `shutdownNativeUi()`.

## Milestone 4 - Tuned Defaults, Dev Tool Migration, and Web Tuning Drawer

## Phase 7A - Bake playtested tuning defaults
- [x] Update legacy default assertions in sim tests (files: tests/test_boids.cpp, tests/test_sim.cpp)
  - In `tests/test_boids.cpp` and `tests/test_sim.cpp`, update any test that hardcodes the old default `fleeWeight` (`3.0f`) or `wolfCooldown` (`30.0f`) on a default-constructed `World`/`TuningConfig` so it either compares against `sim::TuningConfig{}.fleeWeight` / `sim::TuningConfig{}.wolfCooldown` or inserts an explicit `TuningConfig` into `registry.ctx()`.
  - Run the full build and `ctest` suite to confirm all unit tests pass before changing defaults.
- [x] Bake playtested defaults into TuningConfig (files: src/sim/tuning.hpp, tests/test_tuning.cpp)
  - Update default member initializers in `sim::TuningConfig` (`src/sim/tuning.hpp`) to: `separationRadius{1.354f}`, `alignmentRadius{0.163f}`, `cohesionRadius{0.341f}`, `separationWeight{0.045f}`, `alignmentWeight{0.268f}`, `cohesionWeight{0.106f}`, `fleeRadius{5.000f}`, `fleeWeight{0.276f}`, `grassSeekWeight{1.165f}`, `grassArriveRadius{0.300f}`, `steeringFleeRadius{5.000f}`, `grassSeekMinAmount{0.100f}`, `wolfSpeedScale{1.000f}`, `wolfCooldown{2.000f}`, `wolfCatchRadius{0.600f}`, `startingMoney{10.000f}`, `sheepPrice{5.000f}`, `payoutPerLevel{10.000f}`, `mergeThreshold{10.000f}`, `grazeSpeedScale{1.000f}`, `levelIntroSeconds{2.000f}`.
  - Add `TEST_CASE("TuningConfig defaults match playtested values")` in `tests/test_tuning.cpp` checking `fleeWeight == Catch::Approx(0.276f)`, `wolfCooldown == Catch::Approx(2.0f)`, and `grassSeekWeight == Catch::Approx(1.165f)`.

## Phase 7B - Migrate dev cheats into ImGui panel and clean player HUD
- [x] Add dev actions and clipboard export to tuning panel (files: src/view_raylib/tuning_panel.cpp)
  - At the top of the `"Tuning"` ImGui window in `drawTuningPanel()`, add a `"Dev Actions"` row with three buttons: `"Add $50"` (pushes `UiCommand{UiCommand::Type::DevAddMoney, 0.0f, 0.0f, 50.0f, 0}`), `"Clear Grass"` (pushes `UiCommand{UiCommand::Type::DevClearGrass, 0.0f, 0.0f, 0.0f, 0}`), and `"Level 3"` (pushes `UiCommand{UiCommand::Type::DevJumpLevel, 0.0f, 0.0f, 0.0f, 3}`).
  - At the bottom of the `"Tuning"` window, add a `"Copy C++ Defaults"` button that formats all current `sim::TuningConfig` fields as `fieldName = value;` lines into a `std::string` and calls Raylib's `SetClipboardText(str.c_str())`.
  - Keep `src/view_raylib/tuning_panel.cpp` under 250 lines and verify with `xvfb-run -a ./build/sheep_herder --headless-frames=3`.
- [x] Remove dev hotkeys and cheat hints from native HUD (files: src/view_raylib/native_ui.cpp)
  - In `pollCommands()`, delete the `IsKeyPressed(KEY_F1)`, `IsKeyPressed(KEY_F2)`, and `IsKeyPressed(KEY_F3)` branches so dev cheats are triggered exclusively from the `F4` ImGui tuning panel.
  - In `drawHud()`, delete the bottom-left `"F1 +$50   F2 clear grass   F3 level 3"` `DrawText` call so the native player HUD stays clean.
  - Verify with `xvfb-run -a ./build/sheep_herder --headless-frames=3`.

## Phase 7C - Expose tuning in UiSnapshot and add Web Tune Drawer
- [x] Include TuningConfig in UiSnapshot (files: src/sim/ui_contract.hpp, src/sim/world.hpp)
  - In `src/sim/ui_contract.hpp`, include `"sim/tuning.hpp"` and add `TuningConfig tuning{};` to `struct UiSnapshot`.
  - In `src/sim/world.hpp`, populate `snap.tuning = tuning_;` inside `World::snapshot()`.
  - Verify build and `ctest` pass.
- [x] Export tuning fields in web embind snapshot (files: src/view_web/web_ui_bridge.cpp, tests/test_ui_contract.cpp)
  - In `getSnapshot()` in `src/view_web/web_ui_bridge.cpp`, attach a `tuning` JS object (or flat fields on the returned `emscripten::val`) containing all `UiSnapshot::tuning` float fields so `index.html` can read initial slider values.
  - In `tests/test_ui_contract.cpp`, add `TEST_CASE("snapshot exposes active tuning values")` dispatching `SetTuning` for `TuningKey::WolfCooldown` to `5.0f` and asserting `world.snapshot().tuning.wolfCooldown == Catch::Approx(5.0f)`.
- [x] Add collapsible Tune drawer and dev buttons to web HUD (files: src/view_web/index.html)
  - Add a top-right `"Tune [T]"` toggle button (`pointer-events: auto`, min 44px touch target, toggled by click or `T` key) and a collapsible `<aside id="tune-drawer">` panel (`pointer-events: auto`, `max-height: 70vh; overflow-y: auto;`).
  - Inside `#tune-drawer`, add dev action buttons (`"+$50"` -> `sendCommand(3, 50, 0)`, `"Clear Grass"` -> `sendCommand(4, 0, 0)`, `"Level 3"` -> `sendCommand(5, 0, 3)`) and `<input type="range">` sliders for each `TuningKey` (`0..20`) that initialize from `snap.tuning` and call `Module.sendCommand(6, parseFloat(val), keyIndex)` on input.
  - Verify both native (`ctest` + `xvfb-run`) and Emscripten (`emcmake cmake -B build-web -G Ninja && cmake --build build-web`) builds pass cleanly.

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

## Milestone 6 - WebAudio Gesture Unlock & Incremental Upgrades

## Phase 9A - WebAudio gesture unlock and dedicated sound-event drain
- [x] Separate drainSoundEvents from snapshot on sim::World (files: src/sim/world.hpp, tests/test_ui_contract.cpp)
  - In `src/sim/world.hpp`, add `std::vector<SoundEvent> drainSoundEvents()` (which moves `pendingSounds_` into a local vector, clears `pendingSounds_`, and returns it) and remove the `pendingSounds_` drain from `World::snapshot() const` so polling `snapshot()` never steals queued audio events.
  - Update `TEST_CASE("snapshot drains gameplay sound events")` in `tests/test_ui_contract.cpp` to call `world.drainSoundEvents()` and assert `BuySheep` is returned once and drained on the next call.
- [x] Update native main loop to use drainSoundEvents (files: src/main_native.cpp)
  - In `src/main_native.cpp`, replace `snap.events` with `view_raylib::playSoundEvents(world.drainSoundEvents());` each frame.
  - Verify `cmake -B build -G Ninja && cmake --build build -j12 && ctest --test-dir build --output-on-failure` and `xvfb-run -a ./build/sheep_herder --headless-frames=3` pass cleanly.
- [x] Unlock WebAudio synchronously on user gestures (files: src/main_web.cpp, src/view_web/web_ui_bridge.cpp)
  - In `src/main_web.cpp`, define external-linkage `void unlockWebAudio()` (`if (!IsAudioDeviceReady()) { InitAudioDevice(); view_raylib::initSoundFx(); }`), plus three `EM_BOOL` callbacks (`onMouseDown(int, const EmscriptenMouseEvent*, void*)`, `onTouchStart(int, const EmscriptenTouchEvent*, void*)`, `onKeyDown(int, const EmscriptenKeyboardEvent*, void*)`) that call `unlockWebAudio()` and return `EM_FALSE`, registered in `main()` on `EMSCRIPTEN_EVENT_TARGET_WINDOW` via `emscripten_set_mousedown_callback`, `emscripten_set_touchstart_callback`, and `emscripten_set_keydown_callback`. Replace `world.snapshot().events` in `updateFrame()` with `world.drainSoundEvents()`.
  - In `src/view_web/web_ui_bridge.cpp`, forward-declare `void unlockWebAudio();` and call `unlockWebAudio();` at the start of `sendCommand(...)`.
  - Verify `emcmake cmake -B build-web -G Ninja && cmake --build build-web -j12` passes cleanly.

## Phase 9B - Incremental upgrades (Whistle Radius, Pasture Yield, Sheepdog)
- [x] Define upgrade state and costs in sim::upgrades (files: src/sim/upgrades.hpp, tests/test_upgrades.cpp)
  - Create `src/sim/upgrades.hpp` (`#pragma once`, `<algorithm>`, `<cmath>`) in `namespace sim` with `enum class UpgradeId : int { WhistleRadius = 0, PastureYield = 1, Sheepdog = 2, Count = 3 };` and `struct UpgradeState { int whistleLevel{0}; int yieldLevel{0}; int sheepdogLevel{0}; };`.
  - Add inline helpers: `int upgradeLevel(const UpgradeState& u, UpgradeId id)`, `int upgradeCost(const UpgradeState& u, UpgradeId id)` (`15 * (1 << lvl)`), `float whistleRadiusBonus(const UpgradeState& u)` (`0.75f * whistleLevel`), `float yieldMultiplier(const UpgradeState& u)` (`1.0f + 0.25f * yieldLevel`), and `bool purchaseUpgrade(UpgradeState& u, UpgradeId id, float& money)` (checks `money >= cost`, deducts cost, increments level, returns `true`).
  - Add `TEST_CASE("upgrade costs scale exponentially and deduct money")` in `tests/test_upgrades.cpp`.
- [x] Wire upgrades into World economy and UI contract (files: src/sim/ui_contract.hpp, src/sim/world.hpp)
  - In `src/sim/ui_contract.hpp`, include `"sim/upgrades.hpp"`, append `BuyUpgrade` as the last enumerator (`= 7`) in `UiCommand::Type`, and add `UpgradeState upgrades{};` plus `std::array<int, 3> upgradeCosts{15, 15, 15};` to `UiSnapshot`.
  - In `src/sim/world.hpp`, hold `UpgradeState upgrades_{};` (reset in `resetRun()`), populate `snap.upgrades` and `snap.upgradeCosts` in `snapshot()`, and handle `UiCommand::Type::BuyUpgrade` in `dispatch()` via `purchaseUpgrade(upgrades_, ..., money_)` (emitting `SoundId::BuySheep` on success).
- [x] Apply WhistleRadius and PastureYield in world.cpp (files: src/sim/world.cpp, tests/test_upgrades.cpp)
  - In `src/sim/world.cpp`, compute effective flee radius `tuning_.fleeRadius + whistleRadiusBonus(upgrades_)` when syncing `TuningConfig` into `registry_.ctx()`, and multiply grazing speed in `World::graze` by `yieldMultiplier(upgrades_)`.
  - Add `TEST_CASE("PastureYield upgrade increases grass eaten per second")` in `tests/test_upgrades.cpp` verifying faster pasture depletion after `BuyUpgrade` for `UpgradeId::PastureYield`.
- [x] Implement Sheepdog component and AI helpers (files: src/sim/wolf_ai.hpp, src/sim/wolf_ai.cpp)
  - In `src/sim/wolf_ai.hpp` ONLY (do not touch `components.hpp` or `world.cpp`), define `struct Sheepdog { float speed{4.5f}; };` and declare `void spawnSheepdogEntities(entt::registry& registry, int count);` and `void updateSheepdogs(entt::registry& registry, const Pasture& pasture, float dt);` in `namespace sim`.
  - In `src/sim/wolf_ai.cpp`, implement `spawnSheepdogEntities` (spawning `count` entities with `Sheepdog`, `Position`, and `Velocity` inside the arena) and `updateSheepdogs` (moving each `Sheepdog` toward the sheep farthest from its nearest grassy tile via `findNearestGrass` and nudging sheep within `3.0f` units toward that grass target).
- [x] Wire Sheepdogs into World update and level start (files: src/sim/world.cpp, tests/test_upgrades.cpp)
  - In `src/sim/world.cpp` ONLY, call `spawnSheepdogEntities(registry_, upgrades_.sheepdogLevel);` in `World::startLevel` and call `updateSheepdogs(registry_, pasture_, dt);` in `World::update`.
  - Add `TEST_CASE("Sheepdog upgrade spawns dogs on level start")` in `tests/test_upgrades.cpp` verifying that purchasing `UpgradeId::Sheepdog` and calling `confirm()` / `startLevel` spawns a `sim::Sheepdog` entity.
- [x] Render Sheepdogs in world_renderer (files: src/view_raylib/world_renderer.cpp)
  - In `src/view_raylib/world_renderer.cpp`, draw each `sim::Sheepdog` entity as a brown cube (`Color{139, 90, 43, 255}`) with a subtle herding ring (`DrawCircle3D` rotated flat on XZ). Keep under 250 lines.
- [x] Add upgrade buttons to native HUD (files: src/view_raylib/native_ui.cpp)
  - In `src/view_raylib/native_ui.cpp`, render 3 compact upgrade buttons (`Whistle`, `Yield`, `Dog`) below the `Buy Sheep [B]` button during `Playing`, emitting `UiCommand::Type::BuyUpgrade` (`intValue` `0`, `1`, `2`) when clicked and affordable. Keep under 250 lines.
- [x] Add upgrade buttons to web HUD (files: src/view_web/web_ui_bridge.cpp, src/view_web/index.html)
  - In `src/view_web/web_ui_bridge.cpp`, export `upgradeLevels` and `upgradeCosts` arrays on `getSnapshot()`.
  - In `src/view_web/index.html`, render responsive `Whistle`, `Yield`, and `Dog` upgrade buttons next to `Buy Sheep` that display level + cost, disable when `money < cost`, and call `Module.sendCommand(7, 0, id)` on click; verify `build-web` compiles cleanly.
