<a id="factorytower--current-status--roadmap"></a>

# FactoryTower — Current Status

**[Open the visual roadmap](roadmap.html)** for the [next milestone](roadmap.html#next), [first playable run](roadmap.html#first-run), [later ideas](roadmap.html#later) and [approved work](roadmap.html#complete). Priorities can change with playtesting.

## Moving ford

**Approved in play · 2026-12-30.** Run `./factorytower --seed 19` and press **1**. Reach the far bank on flat belts. Start in the **gap between the long yellow-topped wall on the left and the short section just above it**.

- **Seed 19 · A flat detour.** Drag down-right toward the river, down-left along the near bank and down-right across the gravel. Going straight from the gap would build three steel spans.
- **Seed 0 · A flat straight line.** Press **Tab** and drag down-right from the same gap across the gravel. Press **Tab** again to see the detour you built.

Seed 19 keeps seed 1’s bend and shifts the gravel four rows downstream, from rows 13–18 to 17–22. The approved crossings on seeds 0 and 1 are unchanged.

## Seeded river bend

**Approved in play · 2026-12-30.** Run `./factorytower --river-test` to start at the bend on seed 1. Press **Tab** to switch to the approved crossing on seed 0 and back. The camera stays put. Each factory keeps its own belts in memory until you quit. Only the visible factory runs.

On seed 1, press **1** and drag down-right, parallel to the starter bridge.

- **Three steel spans over deep water.** Drag from (32, 12) to (36, 12). The spans shift one tile east compared with seed 0.
- **Five flat belts across gravel.** Drag from (33, 15) to (37, 15). The ford shifts two tiles east.

`./factorytower --seed N` opens the river test on the chosen unsigned integer seed. Its comparison seed is 0, or 1 when starting on 0. The bend varies within rows 12–20 and the ford occupies rows 13–18 or 17–22. Layouts repeat. The rest of the 48×32 quarry stays fixed.

## Eastern crossing

**Approved · 2026-12-30.** `./factorytower` still opens at the quarry with the original crossing and a dry gully. Hold **D + S** together for about a second from the starting view to find the steel bridge. Look for moving turquoise water and the stony ford below it. Press **1** for belts. Drag down-right from bank to bank, parallel to the bridge, once on each route.

- **Three steel spans over deep water.** One tile down-left from the starter crossing, drag from (31, 12) to (35, 12). Only the middle three tiles bridge.
- **Five ordinary belts across the ford.** Four tiles down-left from the starter crossing, drag from (31, 15) to (35, 15). The whole line stays flat, aligned with the gap in the Bastion Wall at (27, 15).

## Opening quarry and HUD approved · 2026-12-30

After seeing the [opening view](../design/renders/quarry.png) at 1280×720, the user approved the visual direction, machinery scale, live belt art and HUD styling (D-024). The [eight starter sprites](../design/assets/starter-kit-review.html) are also approved.

### Fixes verified in game

- **Splitter orientation.** The [brass Y](../design/assets/quarry-junctions.md) matches both outputs in all four rotations, in the placement preview and after placement.
- **Chimney smoke.** Smoke rises from both stack openings even when the smelter is mirrored.
- **Dock clearance.** At 1280×720 the build dock clears the outgoing conveyor, including the two tiles it previously covered.

### Reading the opening scene

- **Production rate.** The IRON PLATE card gives an instantaneous estimate. Each running smelter contributes 30 plates/min scaled by current power satisfaction. The two furnaces have a combined capacity of 60/min. The estimate can fall between cycles and when output backs up. The **made** count tracks completed plates.
- **Open output belt.** The line ends at (25, 12) without a consumer. When the belt fills, both smelters eventually stop. Route plates back to the Core to clear the backlog.
- **Zone 1 ledge.** The eight tiles on top (`x=12..15`, `y=3..4`) accept belts only. A one-tile cliff border blocks all 16 perimeter tiles of the 6×4 rectangle (`x=11..16`, `y=2..5`), including the corners. The ground at `y=6` is usable. Items cannot move between levels.
- **Terrain.** The river, gravel banks and ford follow the same tiles that determine bridge placement. Most ground and distant cliffs come from a [painted backdrop](../assets/sprites/terrain_zone1.jpg). Check the placement preview near painted cliffs.

## What is implemented

### Deterministic simulation

[Pure Blood simulation](../sim/) (`caps: []`) runs at 60 ticks per second. A tile spans 240 units and Tier 1 belts advance 4 units per tick, carrying 60 items/min. One 60/min miner and two 30/min smelters draw 6 MW each from a 24 MW Core. The [simulation tests](../sim/world_tests.blood) cover iron and coal mining, splitting, smelting, river crossings, power scaling, backpressure, conservation and determinism.

### Native Vulkan 2.5D engine

- The [renderer](../app/gpu25d.c) loads custom sprites as straight-alpha RGBA PNGs and builds alpha-weighted mipmaps. The [engine](../app/engine.blood) layers cargo, shadows, furnace spill, Core glow, smoke and cooling plates. SDL3 supplies industrial sound effects and ambient audio.
- The FreeType HUD includes grid power, a brownout warning, plate production, a hover inspector and a six-slot dock. Placement previews show a proximity grid, cyan inputs and amber outputs.
- Drag belts around corners and across rivers to build automatic bridges. The [controls](../README.md#controls) include cursor-centered zoom (0.45×–2.20×), pan, rotate, removal, pause and mute. The project's Hyprland rule opens a centered 1280×720 floating window.
- [Engine tests](../app/engine_tests.blood) cover projection, routing, cursor zoom, dock hit-testing, belt handoffs, bridge placement and terrain landmarks.

## Opening scene QA

Run [`./scripts/qa_verify.sh`](../scripts/qa_verify.sh) and inspect the results (D-022).

- [World sheet](../design/qa/sheet_world.png) — inspect the opening, western Core, eastern river and overview for gaps, seams and stretched cliffs.
- **Eastern crossing** — compare `05_crossings_before.png` and `06_crossings_after.png` in the QA output. The harness checks water motion at tile centers and drags both belts using pointer input. The playtest checks whether you can predict the spans by sight.
- **Seeded bend** — automated QA passed on both seeds. Compare the before and after shots for `07_seed_1` and `07_seed_0`. The harness checks water motion, visible gravel, span positions and a returning bridge after two Tab switches.
- **Moving ford** — compare the before and after shots for `08_seed_19` and `08_seed_0` with `08_seed_19_direct`. The harness checks both flat routes, the three spans on the direct crossing and belt persistence after switching seeds.
- [Belt sheet](../design/qa/sheet_belts.png) — compare cargo on straight sections, turns, splitters and bridges during motion and under backpressure.
- [Interaction sheet](../design/qa/sheet_ux.png) — inspect valid and invalid previews, drag routing, automatic bridging and the brownout alert.
- **Quarry ledge** — check the preview after zooming (`ux_06_plateau_ghost.png`) and the summit loop above the separate belt at the base (`ux_07_plateau_belts.png`). Only the QA harness supplies ore on top. Compare the suggested turn in the last gap (`ux_08_plateau_last.png`) with the blocked cliff preview (`ux_09_plateau_side.png`).
- **Miner hover** — the [QA harness](../app/main.blood) sends pointer input to (10, 9) at the default camera. It checks visibility, selection of the miner and mined ore on (11, 9) or (12, 9). Inspect `design/qa/ux_05_miner_hover.png` for the QUARRY MINER panel and crushing cycle.
- [Gameplay clip](../design/qa/gameplay_clip.mp4) — watch the live pan for item visibility, belt connections and HUD readability.

<a id="ordered-roadmap"></a>

## Approved in play · Belt routing around both loops

The user approved the taller quarry ledge and confirmed that [belt routing](../README.md#try-the-belt-loops) works in game. Try either route in either direction. On a single path without branches, the last belt points back to the open start as soon as the two are side by side.

- **Lower left · 12 belts.** On the irregular loop, move back one tile before releasing. The last turn stays in place and the flow keeps its direction.
- **Quarry summit · 8 belts.** Release beside the start. All four turns connect, even without dragging onto the first belt. Only QA supplies cargo on top.

Keep dragging onto an empty tile to extend the path instead. To override the suggested direction when filling a gap, press **`R`** before clicking.

## Design references

<a id="later--milestone-15--seeded-procedural-worlds--modular-25d-terrain-assets"></a>

- [Seeded terrain](README.md#seeded-terrain) · [Terrain research](procedural-terrain-research.md)

<a id="following--milestone-20--phase-1-full-playable-combat--power-loop"></a>

- [Combat and power](README.md#combat-and-power) · [Phase 1 specification](phase-1-slice.md)
