# FactoryTower

A native Linux **Factorio + Tower Defense** hybrid written in the **[Blood](https://github.com/anomalyco/blood)** programming language, featuring a pure deterministic 60 TPS factory simulation and a custom Vulkan (`wgpu-native` + `SDL3` + FreeType) **2.5D Isometric Sprite Engine**.

**[Open the visual roadmap](docs/roadmap.html)** · [Next milestone](docs/roadmap.html#next) · [First playable](docs/roadmap.html#first-run) · [Later](docs/roadmap.html#later) · [Approved work](docs/roadmap.html#complete)

Open `docs/roadmap.html` in a browser to see how playtesting shapes the plan. For what you can play today, see [current status](docs/STATUS.md).

![Opening quarry with a surface miner feeding two blast smelters through a steel-apron conveyor and dual splitter](design/renders/quarry.png)

## Core Pillars
- **Steady-Flow Logistics & Base-12/60 Ratios:** Continuous Quarry Steel-Apron belts (`60 / 120 / 240 items/min`), exact integer tick math (`60 TPS`, `TILE_UNITS = 240`), and clean power steps (`6 / 12 / 24 / 36 / 72 MW`).
- **Automation-Driven Scale Progression (`1 → 2 → 3`):** Start with a tight tactical pocket, scale into a fortified sector, and expand across frontier river gorges and chokepoints.
- **Power-as-Ammo vs. Belt-Fed Tradeoff:** Energy turrets fire directly off the factory power grid (zero belt logistics, high wave-time brownout risk) while kinetic/ordnance turrets demand steady ammo supply lines.
- **Two-Way Research Loop:** Ammo flows out to the frontline; **Scavenger Drones** sweep wreckage and belt enemy salvage back to the Central Core Lab.
- **100% Custom Grounded Industrial Art:** Sunlit Alpine-Canyon near-future heavy industrial style with custom-generated 2.5D sprites, additive molten glow, smoke plumes, and ultra-clean on-demand ratio HUD.

## Opening quarry

Hover over the [quarry miner](design/assets/quarry-crusher.md) to inspect its crushing cycle. Follow the ore past the [brass Y splitter and circular belt turn](design/assets/quarry-junctions.md) to the two blast smelters. Each furnace can make 30 plates per minute at full power.

The **IRON PLATE** rate estimates production from the furnaces running right now and the power available. The **made** count tracks completed plates. The starting output belt ends at the Bastion line. Route it back to the Core to keep the furnaces running once the belt fills.

The [opening quarry and HUD](docs/visual-direction.md#opening-scene-review) are approved. Visual QA confirmed that the splitter points toward both outputs, smoke rises from the chimneys and the build dock leaves the outgoing belt visible. See the [eight starter sprites](design/assets/starter-kit-review.html), [current limitations](docs/STATUS.md) and [design documents and decisions](docs/README.md).

![Belt Continuity & Backpressure QA](design/qa/sheet_belts.png)

## Architecture
- [`sim/`](sim/) — Pure deterministic Blood simulation (`caps: []`) with a grid, belts, splitters, auto-bridges, miners, smelters, integer power satisfaction, conservation and determinism tests.
- [`app/`](app/) — Native Vulkan `wgpu-native v29` + `SDL3` + FreeType 2.5D sprite engine, procedural `SDL3` audio, interactive build tools, headless `--qa` visual/UX/video verification harness.
- [`assets/sprites/`](assets/sprites/) — Custom straight-alpha RGBA PNG sprites and the painted Zone 1 backdrop.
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
| **`Tab`** (river test only) | Switch between the two crossings at the same camera position and zoom |
| **`Space`** · **`M`** · **`Esc`** | Pause · Mute audio · Quit |

## Reach the far bank on flat belts

Run `./factorytower --seed 19` and press **1**. Start in the **gap between the long yellow-topped wall on the left and the short section just above it**.

- **Seed 19 · Follow the gravel.** Drag down-right toward the river, turn down-left along the near bank, then turn down-right across the gravel. The belt stays flat all the way to the far bank. Going straight from the gap would build three steel spans.
- **Seed 0 · Go straight.** Press **Tab** and drag down-right from the same gap. The gravel lines up with the gap, so the belt stays flat without a turn.

## Compare the river bends

`./factorytower` opens at the usual quarry. Run `./factorytower --river-test` to start at the eastern crossing on seed 1. Press **Tab** to compare it with the original crossing on seed 0. Each seed keeps its own belts until you quit.

Press **1** and drag parallel to the starter bridge, first across moving water and then across the gravel ford. Look for three steel spans over water and a flat belt across gravel. Switch seeds and follow the banks again. See the [two routes](docs/STATUS.md#seeded-river-bend) for exact tiles.

Use `./factorytower --seed N` with an unsigned integer to start at a specific crossing. **Tab** compares it with seed 0, or with seed 1 if you start on 0. The bend and the position of the gravel ford can vary. Different seeds can give the same layout.

## Try the belt loops
Press **`1`** and drag a single belt path without branches. When the last belt sits beside the open start, it points back to the start automatically. Release there to finish the loop or keep dragging onto empty ground to extend the path. Moving back one tile during the same drag leaves the flow unchanged. To set the direction yourself, press **`R`** before clicking.

Try either of the [two approved routes](docs/STATUS.md#ordered-roadmap).

- **Lower left · 12 belts.** Trace a 4×3 rectangle on open ground. On one long side, detour between its two middle tiles. Step one tile outward, one across and one back in.
- **Quarry summit · 8 belts.** Drag along one row of the 4×2 ledge above the smelters and back along the other. Look for four turns.

Only belts fit on top. The one-tile rim blocks placement, and you can start a separate belt at the base. Items cannot move between levels, so the top loop stays empty in normal play. Only the QA harness supplies cargo there. Right-click a belt to remove it.
