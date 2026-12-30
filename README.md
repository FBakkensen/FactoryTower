# FactoryTower

A native Linux **Factorio + Tower Defense** hybrid written in the **[Blood](https://github.com/anomalyco/blood)** programming language, featuring a pure deterministic 60 TPS factory simulation and a custom Vulkan (`wgpu-native` + `SDL3` + FreeType) **2.5D Isometric Sprite Engine**.

![FactoryTower Milestone 1.0 QA World Overview](design/qa/sheet_world.png)

## Core Pillars
- **Steady-Flow Logistics & Base-12/60 Ratios:** Continuous Quarry Steel-Apron belts (`60 / 120 / 240 items/min`), exact integer tick math (`60 TPS`, `TILE_UNITS = 240`), and clean power steps (`6 / 12 / 24 / 36 / 72 MW`).
- **Automation-Driven Scale Progression (`1 → 2 → 3`):** Start with a tight tactical pocket, scale into a fortified sector, and expand across frontier river gorges and chokepoints.
- **Power-as-Ammo vs. Belt-Fed Tradeoff:** Energy turrets fire directly off the factory power grid (zero belt logistics, high wave-time brownout risk) while kinetic/ordnance turrets demand steady ammo supply lines.
- **Two-Way Research Loop:** Ammo flows out to the frontline; **Scavenger Drones** sweep wreckage and belt enemy salvage back to the Central Core Lab.
- **100% Custom Grounded Industrial Art:** Sunlit Alpine-Canyon near-future heavy industrial style with custom-generated 2.5D sprites, additive molten glow, smoke plumes, and ultra-clean on-demand ratio HUD.

## Current Milestone: 1.0 Complete (`22/22` Tests · `0` Lint Findings)
See [`docs/STATUS.md`](docs/STATUS.md) for the full status snapshot and [`docs/README.md`](docs/README.md) for the complete living design specification & decision log (`D-001`–`D-023`).

![Belt Continuity & Backpressure QA](design/qa/sheet_belts.png)

## Architecture
- [`sim/`](sim/) — Pure deterministic Blood simulation (`caps: []`): grid, belts, splitters, auto-bridges, miners, smelters, integer power satisfaction, conservation & determinism tests (`14` tests).
- [`app/`](app/) — Native Vulkan `wgpu-native v29` + `SDL3` + FreeType 2.5D sprite engine, procedural `SDL3` audio, interactive build tools, headless `--qa` visual/UX/video verification harness (`8` tests).
- [`assets/sprites/`](assets/sprites/) — Custom premultiplied-alpha matted 2.5D sprites.
- [`scripts/qa_verify.sh`](scripts/qa_verify.sh) — One-command `check` → `lint` → `test` → `build` → headless Vulkan `--qa` → `ffmpeg` contact sheets & gameplay MP4 verification gate.

## Prerequisites (Linux)
- [Blood `v0.0.26`](https://github.com/anomalyco/blood) (`blood` on `PATH`)
- `clang` / `lld`
- `wgpu-native` (`libwgpu_native`), `SDL3`, `freetype2`, `libpng`, `libjpeg`
- `ffmpeg` (for QA contact sheets and MP4 gameplay clips)

## Build, Verify & Run
```bash
# Run the full automated verification gate (check, lint, test, build, headless Vulkan QA + sheets/MP4)
./scripts/qa_verify.sh

# Or build & launch directly
blood build --dev app.main -o factorytower
./factorytower
```

### Controls
| Input | Action |
|---|---|
| **Left-click / Drag** | Place building or auto-route Quarry Apron belts (auto-turns 90° corners & auto-bridges rivers) |
| **Right-click / Drag** or **`X`** | Remove building |
| **Middle-drag** or **`WASD` / Arrows** | Pan camera |
| **Mouse Wheel** or **`+` / `-`** | Cursor-centered zoom |
| **`1`–`5`** or **Click Build Dock** | Select Belt / Splitter / Miner / Smelter / Wall |
| **`R`** (or Dock `Dir` slot) | Rotate placement direction |
| **`Space`** · **`M`** · **`Esc`** | Pause · Mute audio · Quit |

## Next Up
- **Milestone 1.5:** Seeded procedural Alpine-Canyon world generation in `sim/` + modular 2.5D terrain asset kit (Vulkan splat-blended ground, dual-scrolling turquoise river caustics, 15-sprite Dual-Grid 1:1 cliff atlas, Poisson-disk props) — see [`docs/procedural-terrain-research.md`](docs/procedural-terrain-research.md).
- **Milestone 2.0:** Phase 1 combat quartet, Coal Boiler & Capacitor Bank surge/brownout loop, Scavenger Drones, player-triggered waves, and Waves 1–5 — see [`docs/phase-1-slice.md`](docs/phase-1-slice.md).
