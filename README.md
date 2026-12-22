# Isometric Sheep Herder

[![Deploy Web Demo](https://github.com/Kludgy/sheep-herder/actions/workflows/deploy.yml/badge.svg)](https://github.com/Kludgy/sheep-herder/actions/workflows/deploy.yml)
[![Release Bundles](https://github.com/Kludgy/sheep-herder/actions/workflows/release.yml/badge.svg)](https://github.com/Kludgy/sheep-herder/actions/workflows/release.yml)
![C++20](https://shields.io/badge/C%2B%2B-20-blue.svg)
![Raylib 5.5](https://shields.io/badge/Raylib-5.5-orange.svg)
![EnTT](https://shields.io/badge/EnTT-3.14-green.svg)

An isometric incremental sheep-herding game built in C++20 with **EnTT** and **Raylib 5.5**, targeting native desktop (Linux, Windows, macOS) and **WebAssembly** (Emscripten + HTML5/WebAudio).

**[Play Live Web Demo](https://kludgy.github.io/sheep-herder/)**

---

## Gameplay & Features

- **Boids & Steering Herding:** Guide your flock across `10x10` pasture tiles using cursor repulsion, damped velocity steering, and `1/d` richness-weighted grass seeking.
- **Tier Merging & Economy:** Buy Tier 1 sheep, clear pastures for scaled payouts, and automatically merge 10 Tier-`N` sheep into a faster-grazing Tier-`(N+1)` sheep (up to Tier 24).
- **Wolves & Upgrades:** Defend your flock from wolves starting on Level 3 and invest earnings into **Whistle Radius**, **Pasture Yield**, and autonomous **Sheepdog** herders.
- **Procedural Chiptune Audio:** Game Boy–inspired pulse, triangle, and LFSR noise sound effects synthesized in C++ (`sound_fx.cpp`) for both native audio and WebAudio.
- **Live Property Grid & Dev Tools:** Press **`F4`** (native Dear ImGui) or **`T`** (web drawer) to tweak simulation constants in real time, preview SFX on the soundboard, and copy C++ defaults.

---

## Controls

| Action | Native Desktop | Web / Mobile |
| :--- | :--- | :--- |
| **Herd Sheep** | Move mouse cursor | Move mouse or drag touch on canvas |
| **Start / Advance** | `Space` or Left Click | `Space` or **Confirm** button |
| **Buy Tier 1 Sheep** | `B` or **Buy Sheep** button | `B` or **Buy Sheep** button |
| **Toggle Tuning & SFX Panel** | `F4` | `T` or **Tune [T]** button |
| **Dev Cheats (when Tuning open)** | `F1` (+$50), `F2` (Clear Grass), `F3` (Level 3) | `1` (+$50), `2` (Clear Grass), `3` (Level 3) |

---

## Architecture

- **`src/sim/` (`sheep_sim`):** Pure headless C++20 + EnTT simulation library with zero graphics/audio dependencies, driving views via `UiSnapshot` and `UiCommand`.
- **`src/view_raylib/` (`sheep_view_raylib`):** Isometric 3D renderer, native HUD, Dear ImGui (`rlImGui`) property grid, and procedural PCM audio synthesizer.
- **`src/view_web/`:** Emscripten `embind` bridge (`web_ui_bridge.cpp`) and responsive mobile-friendly HTML/CSS HUD (`index.html`).
- **`tests/` (`test_sim`):** Catch2 unit and regression test suite (`ctest`).

---

## Building Locally

```bash
# Run headless smoke checks and Catch2 unit tests
./scripts/dev.sh test

# Build and launch native desktop build
./scripts/dev.sh native

# Build and serve WebAssembly build locally (requires emsdk on PATH)
./scripts/dev.sh web
```
