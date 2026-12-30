# FactoryTower — Current Status & Roadmap

> Last updated: **2026-12-30** · Milestone **1.0 Complete & Visually Verified** (`22/22` tests, `0` lint findings, `12/12` headless Vulkan QA checks).

---

## What Is Built & Verified Today

### 1. Deterministic Simulation (`sim/` — Pure Blood, `caps: []`)
- **Tick & Ratio Math:** Exact `60 TPS` (`3,600 ticks/min`), `TILE_UNITS = 240`, `T1_BELT_SPEED = 4` (`60 items/min`), Base-12/60 rates (`60/m` Miner, `30/m` Smelter, `24 MW` Core, `6 MW` Miner/Smelter).
- **Mechanics Implemented:** `48×32` Zone 1 starter map (`World.new_zone1_demo()`), Quarry Apron belts, Dual Splitters, Iron/Coal mining, Blast Smelting, automatic Steel Truss Bridges over River tiles, exact integer power satisfaction (`50%` brownout scaling), backpressure recovery, 10-minute zero-drift item conservation, and deterministic `state_hash`.
- **Tests:** **14/14 passing** in [`sim/world_tests.blood`](../sim/world_tests.blood).

### 2. Native Vulkan 2.5D Isometric Sprite Engine (`app/` — `wgpu-native v29` + `SDL3` + FreeType)
- **Custom Matted 2.5D Sprites (`assets/sprites/`):** Central Core, Blast Smelter, Bastion Wall, Steel Truss Auto-Bridge, approved **Outdoor Quarry Steel-Apron Conveyor (Option A)**, and saved Deep Drill standing in as temporary Miner.
- **Renderer (`app/gpu25d.c`, `app/engine.blood`):**
  - Alpha-weighted mipmaps, soft directional cast shadows, additive molten furnace spill & Core reactor glow, rising smoke wisps, glowing hot-to-silver cooling iron plates, bolted-steel 90° belt corner plates & dual splitters.
  - Endless seamless alpine ground base synthesized from `terrain_zone1.jpg` beneath softly feathered hero canyon vista (zero hard edges or void at any pan/zoom).
  - Staggered `depth - 1` isometric painter's-order layering so moving AND backed-up belt items remain 100% visible across straight runs, 90° corners, splitters, and bridges in all 4 directions.
  - Anti-aliased FreeType HUD (`GRID` power card with red brownout alert state, `IRON PLATE` throughput card, on-demand top-right Ratio Inspector with amber leader line, clickable 6-slot miniature sprite Build Dock).
  - Procedural `SDL3` industrial SFX (`app/audio3d.c`: place, remove, click, muteable ambient hum).
- **Controls & Feel:**
  - Auto-turning belt drag-routing (hold LMB and drag around 90° corners and across rivers into automatic bridges)
  - Real translucent sprite placement ghost with cyan **IN** / amber **OUT** directional chevrons & proximity grid
  - Cursor-centered zoom (`0.45×`–`2.20×`), smooth `WASD`/Arrow/middle-drag pan, `R` rotate, `RMB`/`X` remove, `Space` pause, `M` mute, `Esc` quit
  - Floating `1280×720` centered Hyprland window via `~/.config/hypr/hyprland.lua`.
- **Tests:** **8/8 passing** in [`app/engine_tests.blood`](../app/engine_tests.blood) (projection roundtrip, drag routing, cursor zoom, Build Dock hit-testing, belt Bezier/handoff continuity, real `step_ui_interaction` L-drag + Auto-Bridge, and terrain landmark bounds).

### 3. Permanent Automated Visual, UX & Gameplay Video QA (`scripts/qa_verify.sh`)
- One-command gate (`./scripts/qa_verify.sh`) runs `blood check` → `blood lint` (**0 findings**) → `blood test` (**22/22**) → `blood build --dev` → `./factorytower --qa design/qa` (**12/12 checks PASS**) → `ffmpeg` contact sheets + `gameplay_clip.mp4` in ~10 seconds.
- Verified outputs committed in `design/qa/`:
  - [`design/qa/sheet_world.png`](../design/qa/sheet_world.png) — Default, Core West, River East, Full Overview (`0.00%` void)
  - [`design/qa/sheet_belts.png`](../design/qa/sheet_belts.png) — 4-phase moving + `16/16` backed-up belt visibility
  - [`design/qa/sheet_ux.png`](../design/qa/sheet_ux.png) — Valid/invalid ghosts, auto-turn L-drag + Auto-Bridge, red Brownout HUD
  - [`design/qa/gameplay_clip.mp4`](../design/qa/gameplay_clip.mp4) — 3-second real-time 60 TPS pan clip

---

## Known Current Placeholders (Intentional Narrow Scope)
1. **Single backdrop image (`terrain_zone1.jpg`):** Currently sits beneath the `48×32` logical grid (with seamless tiled alpine ground around it). Logical `.Cliff` and `.River` tiles do not yet match modular terrain art 1:1 across arbitrary seeds. **Addressed next in Milestone 1.5.**
2. **Miner sprite stand-in:** `assets/sprites/miner.png` currently uses the saved Deep Drill concept (`hero-drill-concept.jpg`), which reads more like a deep oil/core drill than a surface quarry ore miner. Keep it for future deep drilling and generate a dedicated low-profile rotary **Quarry Ore Crusher** sprite next.

---

## Ordered Roadmap (Next Steps)

### Next Up — Milestone 1.5 · Seeded Procedural Worlds & Modular 2.5D Terrain Assets (D-023)
Full research blueprint is already written in [`docs/procedural-terrain-research.md`](procedural-terrain-research.md).
1. **Align on Procedural Terrain Visual Kit & Seed Layout** with the user (narrow visual prototype first!).
2. **Generate Custom Modular Terrain Assets** (~21 custom `2A + 2B` pieces, zero stock packs):
   - 4 seamless `512×512` ground textures (`alpine_grass`, `quarry_dirt`, `ochre_scree`, `river_gravel`) + `river_caustics.png`
   - 15-sprite Dual-Grid red-ochre canyon cliff atlas (`cliff_atlas.png`) aligned **1:1** to `.Cliff` tiles
   - Custom ore vein decals, 2 pine clusters, 2 boulders, 3 ground decals
3. **Implement Seeded World-Gen in `sim/`:** Macro-first sector skeleton (`Zone 1 → 2 → 3`, Core pad, Bastion chokepoint, perturbed winding turquoise river gorge + guaranteed shallow Fords, warped spot-noise ore patches) + BFS playability validator tested across 100+ seeds.
4. **Implement Vulkan Splat-Blending + Dual-Grid Cliff + Poisson Prop Renderer in `app/`** and verify 3 distinct seeds side-by-side through `./scripts/qa_verify.sh`.

### Following — Milestone 2.0 · Phase 1 Full Playable Combat & Power Loop
Full spec in [`docs/phase-1-slice.md`](phase-1-slice.md).
1. Generate remaining Phase 1 custom sprites: dedicated **Quarry Ore Crusher Miner**, **Coal Boiler (+72 MW)**, **Capacitor Bank (720 MJ / +36 MW)**, **Ordnance Press**, **Tech Assembler**, **Twin Autocannon**, **Arc Discharge Pylon**, **Scavenger Drone Bay + Drone**, and **Skitter-Drone / Shielded Strider / Armored Breacher** enemies.
2. Implement Phase 1 Power/Capacitor surge & brownout simulation, combat/projectiles, Scavenger Drones returning salvage to Core Lab, player-triggered **"Send Next Wave"** button, and Waves 1–5 unlocking the Zone 2 river crossing.
3. Expand `./scripts/qa_verify.sh` with live combat wave & brownout-recovery QA scenarios.
