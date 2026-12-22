# Project: Isometric Sheep Herder (C++20)

## Role & Workflow Rules
- **Architect / Planner**: Designs architecture, updates `PLAN.md` with small atomic tasks (`- [ ] ...`), and never runs long compiler retry loops.
- **Worker**: Implements ONE unchecked task at a time from `PLAN.md`, keeps changes localized to 1–2 files, verifies build + tests, and **never edits `PLAN.md`** (the outer automation script marks `[x]` upon verification).

## Architecture & Code Rules
1. **Strict Simulation Decoupling**: `src/sim/` MUST NEVER `#include "raylib.h"` or depend on rendering/windowing headers. All simulation state lives in `sim::World` backed by `entt::registry` so gameplay logic runs completely headlessly.
2. **File Size & Style**: Keep individual `.hpp` and `.cpp` files under 250 lines. Favor plain data structs/components and free functions or clean systems over deep inheritance hierarchies.
3. **Headless Smoke Flag**: `src/main.cpp` must accept `--headless-frames=N` (exit cleanly after rendering `N` frames) so automated CI can verify rendering under `xvfb-run`.
4. **Cross-Platform Portability**: Avoid OS-specific headers (`unistd.h`, `windows.h`). Keep code compatible with Linux (GCC/Clang), Windows (MSVC), macOS, and WebAssembly (`__EMSCRIPTEN__`).

## Build & Dependencies
- **Build Tool**: CMake 3.20+ using the Ninja generator (`cmake -B build -G Ninja`).
- **Dependencies via `FetchContent`**:
  - **EnTT** (`v3.14.0` from `https://github.com`)
  - **Raylib** (`5.5` from `https://github.com`, set `BUILD_EXAMPLES OFF`)
  - **Catch2** (`v3.7.1` from `https://github.com`)
- **CMake Targets**:
  1. `sheep_sim`: Static library (`src/sim/*.cpp`), public include `src/`, links **only** `EnTT::EnTT`.
  2. `sheep_herder`: Main executable (`src/main.cpp`, `src/render/*.cpp`), links `sheep_sim` and `raylib`. Configure `if(EMSCRIPTEN)` cleanly (`CMAKE_EXECUTABLE_SUFFIX ".html"` and `-sUSE_GLFW=3`).
  3. `test_sim`: Test executable (`tests/*.cpp`), links `sheep_sim` and `Catch2::Catch2WithMain`, registered with `enable_testing()` and `catch_discover_tests(test_sim)`.

## Mandatory Verification Loop
Before considering ANY task complete, run and pass both commands with exit code 0:
1. `cmake --build build -j12 && ctest --test-dir build --output-on-failure`
2. `xvfb-run -a ./build/sheep_herder --headless-frames=3` (whenever rendering or `main.cpp` is touched)

## Game Design Specification
- **Perspective & Art**: Isometric orthographic 3D camera with flat-shaded geometric primitives (whitebox procedural cubes/polygons) inside a `[-10, 10]` fenced arena.
- **Core Loop & Pasture**: Single-player, level-based incremental herding game. A 10x10 `sim::Pasture` grid holds grass tiles (`0.0..1.0`). A level completes when `pasture.totalRemaining() <= 0.01f`, awarding a money payout that scales upward each level and transitioning through `sim::GameState` (`TitleScreen -> LevelIntro -> Playing -> LevelComplete`, or `GameOver` if all sheep are lost).
- **Sheep & Merging**:
  - Players spend money to buy Tier 1 sheep.
  - Whenever the flock contains `>= 10` sheep of Tier $N$, automatically merge 10 of them into 1 sheep of Tier $N+1$ with `2.0x` the grazing speed (this stacks multiplicatively: Tier $N$ grazes at $2^{N-1}$ speed).
- **Flocking & Player Input**:
  - Sheep flock together (separation, alignment/cohesion), seek remaining grass tiles, and flee away from the player's world-space mouse cursor raycast on the ground plane.
- **Wolves (Level 3+)**:
  - Starting on Level 3, spawn `max(0, level - 2)` wolves per level inside the arena.
  - Wolves chase the nearest sheep. On contact, the wolf permanently deletes that sheep from the flock and enters a `30.0s` hunting cooldown before it can chase/eat again.

## Cloud Worker Profile & Task-Slicing Rules
- **Worker Runtime**: Cloud coding worker via Aider (`--edit-format diff`, single pass per attempt; build and test verification is run externally by `overnight.sh`). Include 3–4 surrounding context lines in `SEARCH/REPLACE` blocks so diffs apply cleanly on the first try.
- **Keep C++ Simple**: Prefer explicit structs, plain loops, and concrete helper methods over complex EnTT template metaprogramming.
- **PLAN.md Two-Level Task Format**: Every task in `PLAN.md` MUST use a short top-level checkbox header (under 100 chars) followed by 2-space indented sub-bullets containing full, explicit implementation specs:
  ```markdown
  - [ ] Short imperative title (files: path1, path2)
    - Exact function signature, header includes, and step-by-step algorithm details.
    - Concrete edge cases, constants, or Raylib 5.5 API calls (leave zero ambiguity).
    - Exact Catch2 `TEST_CASE` name, setup, action, and `REQUIRE` assertions.
  ```
  - Keep the top-level `- [ ]` line concise (under 100 characters) and always include `(files: path1, path2)` (max 2 files).
  - Never put nested `- [ ]` checkboxes inside sub-bullets (use plain `- ` for sub-bullets).
- **Strict Layer Split**: Never combine `src/sim/` logic and `src/render/` drawing in the same task checkbox.
- **Behavior-Tested Tasks**: Never leave an untested stub—every `src/sim/` task MUST implement a complete gameplay behavior (including any private helpers it needs) AND add a Catch2 `TEST_CASE` asserting its observable state change in the same task.
