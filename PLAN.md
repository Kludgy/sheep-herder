# Plan: Isometric Sheep Herder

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
- [ ] Wolf chase nearest sheep
- [ ] Delete sheep on contact, 30.0s hunting cooldown

## Phase 4 - Polish
- [ ] Remove const_cast: in `Renderer::drawFrame` delete the lines that compute `cursor`, build `mutableWorld` and call `setCursor`; keep the signature `void drawFrame(const sim::World& world)`. In `src/main.cpp`, at the top of the frame loop before `world.update(dt)`, add `const sim::Position cursor = renderer.cursorGroundPosition(); world.setCursor(cursor.x, cursor.z);` (files: src/main.cpp, src/render/renderer.cpp)
- [ ] Single camera helper: add `Camera3D makeCamera()` in the anonymous namespace of renderer.cpp returning the existing camera (position {12,12,12}, target {0,0,0}, up {0,1,0}, fovy 30, CAMERA_ORTHOGRAPHIC); use it in `cursorGroundPosition` and `drawFrame`; delete the unused local `Camera3D` in `Renderer::init` (files: src/render/renderer.cpp)
- [ ] Extract HUD: add private `void drawHud(const sim::World& world) const;` to Renderer; move the existing `DrawText(TextFormat("Level %d  Grass %.1f  Money %.0f", ...), 12, 12, 20, DARKGRAY)` call into it; call `drawHud(world)` after `EndMode3D()` and before `EndDrawing()` (files: src/render/renderer.hpp, src/render/renderer.cpp)
- [ ] HUD flock tiers: in `drawHud`, for tier t = 1..8 where `world.sheepCountOfTier(t) > 0`, draw `TextFormat("Tier %d x%d", t, (int)count)` at (12, 36 + 22*line) with `DrawText(..., 20, DARKGRAY)` (files: src/render/renderer.cpp)
- [ ] Level banner: in `Renderer::drawHud`, while `world.bannerTimer() > 0.0f`, draw `TextFormat("Level %d", world.level())` and `TextFormat("Payout: +%.0f", world.lastPayout())` centred horizontally using `MeasureText(const char*, int)` with `width_` and `DrawText` at y = height_/3 and height_/3 + 40, size 32 (files: src/render/renderer.cpp)
- [ ] Emscripten web build verification
