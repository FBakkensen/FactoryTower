# FactoryTower — Current Status & Roadmap

## Opening quarry and HUD approved · 2026-12-30

After seeing the [opening view](../design/renders/quarry.png) at 1280×720, the user approved the visual direction, machinery scale, live belt art and HUD styling (D-024). The [eight starter sprites](../design/assets/starter-kit-review.html) are also approved.

### Fixes verified in game

- **Splitter orientation.** The [brass Y](../design/assets/quarry-junctions.md) matches both outputs in all four rotations, in the placement preview and after placement.
- **Chimney smoke.** Smoke rises from both stack openings even when the smelter is mirrored.
- **Dock clearance.** At 1280×720 the build dock clears the outgoing conveyor, including the two tiles it previously covered.

### Reading the opening scene

- **Production rate.** The IRON PLATE card gives an instantaneous estimate. Each running smelter contributes 30 plates/min scaled by current power satisfaction. The two furnaces have a combined capacity of 60/min. The estimate can fall between cycles and when output backs up. The **made** count tracks completed plates.
- **Open output belt.** The line ends at (25, 12) without a consumer. When the belt fills, both smelters eventually stop. Route plates back to the Core to clear the backlog.
- **Painted terrain.** The renderer blends sections of [one backdrop](../assets/sprites/terrain_zone1.jpg) over tiled ground around the quarry, western Core and eastern crossing. Painted cliffs and riverbanks can diverge from the 48×32 placement grid. Use the placement ghost to check buildability. Tile-aligned terrain is planned for Milestone 1.5.

## What is implemented

### Deterministic simulation

[Pure Blood simulation](../sim/) (`caps: []`) runs at 60 ticks per second. A tile spans 240 units and Tier 1 belts advance 4 units per tick, carrying 60 items/min. One 60/min miner and two 30/min smelters draw 6 MW each from a 24 MW Core. The [simulation tests](../sim/world_tests.blood) cover iron and coal mining, splitting, smelting, river crossings, power scaling, backpressure, conservation and determinism.

### Native Vulkan 2.5D engine

- The [renderer](../app/gpu25d.c) loads eight straight-alpha RGBA PNG sprites and builds alpha-weighted mipmaps. The [engine](../app/engine.blood) layers cargo, shadows, furnace spill, Core glow, smoke and cooling plates. SDL3 supplies industrial sound effects and ambient audio.
- The FreeType HUD includes grid power, a brownout warning, plate production, a hover inspector and a six-slot dock. Placement previews show a proximity grid, cyan inputs and amber outputs.
- Drag belts around corners and across rivers to build automatic bridges. The [controls](../README.md#controls) include cursor-centered zoom (0.45×–2.20×), pan, rotate, removal, pause and mute. The project's Hyprland rule opens a centered 1280×720 floating window.
- [Engine tests](../app/engine_tests.blood) cover projection, routing, cursor zoom, dock hit-testing, belt handoffs, bridge placement and terrain landmarks.

## Opening scene QA

[`./scripts/qa_verify.sh`](../scripts/qa_verify.sh) passed (D-022). Visual review covered the three fixes, all three contact sheets and all 90 frames of the gameplay clip.

- [World sheet](../design/qa/sheet_world.png) — inspect the opening, western Core, eastern river and overview for gaps, seams and stretched cliffs.
- [Belt sheet](../design/qa/sheet_belts.png) — compare cargo on straight sections, turns, splitters and bridges during motion and under backpressure.
- [Interaction sheet](../design/qa/sheet_ux.png) — inspect valid and invalid previews, drag routing, automatic bridging and the brownout alert.
- **Miner hover** — the [QA harness](../app/main.blood) sends pointer input to (10, 9) at the default camera. It checks visibility, selection of the miner and mined ore on (11, 9) or (12, 9). Inspect `design/qa/ux_05_miner_hover.png` for the QUARRY MINER panel and crushing cycle.
- [Gameplay clip](../design/qa/gameplay_clip.mp4) — watch the live pan for item visibility, belt connections and HUD readability.

## Ordered Roadmap

### Next · Refine the quarry cliff join and check belt placement (D-023)

The user approved the look of the [4×2 cliff study](../design/assets/terrain-study/README.md) at gameplay zoom. The temporary scene used a mirrored outcrop to join two 2×2 pieces, reversing the lighting and repeating the rocks. The playable quarry still uses the painted backdrop.

Replace the mirror with a dedicated connector. When feasible, review the small patch in the quarry before expanding the kit. Does the join look natural and make it clear where belts can be placed along the cliff?

### Later · Milestone 1.5 · Seeded Procedural Worlds & Modular 2.5D Terrain Assets
See the [terrain research](procedural-terrain-research.md).
1. Agree on the seed layout.
2. **Generate Custom Modular Terrain Assets** (~21 custom `2A + 2B` pieces, zero stock packs):
   - 4 seamless `512×512` ground textures (`alpine_grass`, `quarry_dirt`, `ochre_scree`, `river_gravel`) + `river_caustics.png`
   - 15-sprite Dual-Grid red-ochre canyon cliff atlas (`cliff_atlas.png`) aligned **1:1** to `.Cliff` tiles
   - Custom ore vein decals, 2 pine clusters, 2 boulders, 3 ground decals
3. **Implement Seeded World-Gen in `sim/`:** Macro-first sector skeleton (`Zone 1 → 2 → 3`, Core pad, Bastion chokepoint, perturbed winding turquoise river gorge + guaranteed shallow Fords, warped spot-noise ore patches) + BFS playability validator tested across 100+ seeds.
4. **Implement Vulkan Splat-Blending + Dual-Grid Cliff + Poisson Prop Renderer in `app/`** and verify 3 distinct seeds side-by-side through `./scripts/qa_verify.sh`.

### Following — Milestone 2.0 · Phase 1 Full Playable Combat & Power Loop
Full spec in [`docs/phase-1-slice.md`](phase-1-slice.md).
1. Generate remaining Phase 1 custom sprites: **Coal Boiler (+72 MW)**, **Capacitor Bank (720 MJ / +36 MW)**, **Ordnance Press**, **Tech Assembler**, **Twin Autocannon**, **Arc Discharge Pylon**, **Scavenger Drone Bay + Drone**, and **Skitter-Drone / Shielded Strider / Armored Breacher** enemies.
2. Implement Phase 1 Power/Capacitor surge & brownout simulation, combat/projectiles, Scavenger Drones returning salvage to Core Lab, player-triggered **"Send Next Wave"** button, and Waves 1–5 unlocking the Zone 2 river crossing.
3. Expand `./scripts/qa_verify.sh` with live combat wave & brownout-recovery QA scenarios.
