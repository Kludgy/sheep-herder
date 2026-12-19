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
- [ ] Spawn `max(0, level - 2)` wolves from level 3
- [ ] Wolf chase nearest sheep
- [ ] Delete sheep on contact, 30.0s hunting cooldown

## Phase 4 - Polish
- [ ] HUD (level, grass quota, money, flock tiers)
- [ ] Level intro / completion screens
- [ ] Emscripten web build verification
