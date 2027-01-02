# FactoryTower

A native Linux **Factorio + Tower Defense** hybrid written in the **[Blood](https://github.com/anomalyco/blood)** programming language, featuring a pure deterministic 60 TPS factory simulation and a custom Vulkan (`wgpu-native` + `SDL3` + FreeType) **2.5D Isometric Sprite Engine**.

**[Open the visual roadmap](docs/roadmap.html)** · [Next milestone](docs/roadmap.html#next) · [First playable](docs/roadmap.html#first-run) · [Later](docs/roadmap.html#later) · [Approved work](docs/roadmap.html#complete)

Open `docs/roadmap.html` in a browser to see how playtesting shapes the plan. For what you can play today, see [current status](docs/STATUS.md).

**You start with a Central Core and a Bastion Wall.** Build your own factory, from the first miner to the belts that carry plates back to the Core. [Restart game](#world-and-grid) gives you the same opening on your chosen map and discards all progress once you confirm.

![The starting quarry on seed 0 before the first machine is placed](design/qa/10_launch.png)

## Core Pillars
- **Steady-Flow Logistics & Base-12/60 Ratios:** Continuous Quarry Steel-Apron belts (`60 / 120 / 240 items/min`), exact integer tick math (`60 TPS`, `TILE_UNITS = 240`), and clean power steps (`6 / 12 / 24 / 36 / 72 MW`).
- **Automation-Driven Scale Progression (`1 → 2 → 3`):** Start with a tight tactical pocket, scale into a fortified sector, and expand across frontier river gorges and chokepoints.
- **Power-as-Ammo vs. Belt-Fed Tradeoff:** Energy turrets fire directly off the factory power grid (zero belt logistics, high wave-time brownout risk) while kinetic/ordnance turrets demand steady ammo supply lines.
- **Two-Way Research Loop:** Ammo flows out to the frontline; **Scavenger Drones** sweep wreckage and belt enemy salvage to the Tech Assembler, which supplies Tech Packs to the Core Lab.
- **100% Custom Grounded Industrial Art:** Sunlit Alpine-Canyon near-future heavy industrial style with custom-generated 2.5D sprites, additive molten glow, smoke plumes, and ultra-clean on-demand ratio HUD.

## Opening quarry

Run `./factorytower` to start on seed 0 with a 9×9 clearing around the Core in a **128×96 world**. Two iron deposits and one coal deposit lie outside the clearing. You can reach all three by flat belt. Pan past the quarry to find more building space between the ridges.

1. Press **3** and aim at a grid intersection on the edge of the blue-grey iron. Cover two iron tiles and two clear ground tiles to preview **30 ore/min**, enough for one smelter at default settings. Use **R** to turn the miner and **F** to move its amber outlet to the other lane. Leave room for a belt and click to build.
2. Press **1** to [drag an ore belt from the miner](#controls). Press **4** and aim at a grid intersection beside its last belt. Line up the smelter’s cyan intake with the belt. **R** rotates the preview and **F** moves both ports to the other lane. Click to build, then use **1** to run a belt from the amber outlet to any edge of the Core pad.
3. Watch **IRON PLATE** for the number of plates finished in the last 60 seconds of game time. During the first minute it shows the count since the game started and the elapsed time. **Made** tracks the total for this game. At [default balance](#balance), a miner covering four iron tiles can feed two smelters through a [splitter](design/assets/quarry-junctions.md) for a total of 60 plates per minute.

**[Make a shell](docs/STATUS.md#first-shell)**

- Feed plates from a smelter to the cyan inlet of an **Ordnance Press** with **6**. Use **R** to rotate the preview and **F** to switch lanes. Lay three belts from the amber outlet with **1**.
- Press **Q** over empty ground and click the press. A plate stays in the input count until the cycle finishes. Look for red-tipped shells on the belt.
- When nine shells fill the belts, the tenth waits inside. Extend the belt and watch the held shell leave and the cycle restart.

**[Building costs](docs/STATUS.md#construction-stock).** Start with 60 iron plates. The dock shows available plates and the price of each tool. Belts and bridges cost 1 per tile, splitters 4, miners, smelters and presses 12 each and walls 2. A red price means you need more for a new build. Replacing a belt or wall credits its refund first. An unaffordable placement leaves the tile alone.

**[Core stock](docs/STATUS.md#core-ports-and-recovery).** Point a belt into one of the three openings on each side. The Core keeps iron plates. Iron ore, coal and shells wait on their belts, even with **Unlimited** selected.

**Admit one more plate**

- Press **Space** to pause a working line. Press **Q** over empty ground, click the Core and set the plate limit to the current stock.
- Press **Space** again. The next plate waits on the belt. Click **+** to admit it. Lowering the limit keeps every plate already stored.
- Set **0** to stop deliveries of plates. Choose **Unlimited** to accept every plate. Click it again to restore the previous limit.

**Dismantling.** Right-click a paid building to refund its original cost, even above the intake limit. The starting wall cost nothing. Cargo goes to recovery separately. Hover over the Core to see how much is waiting. Point a belt outward to put that cargo back on the line. Stored plates stay in the Core.

### Quarry demo

The prebuilt **48×32 quarry** below is the [approved visual reference](docs/visual-direction.md#opening-scene-review) used for river diagnostics and QA. See the [eight starter sprites](design/assets/starter-kit-review.html), [current limitations](docs/STATUS.md) and [design documents and decisions](docs/README.md).

![Quarry demo with a surface miner feeding two blast smelters through a steel-apron conveyor and dual splitter](design/renders/quarry.png)

![Belt Continuity & Backpressure QA](design/qa/sheet_belts.png)

## Architecture
- [`sim/`](sim/) — Pure deterministic Blood simulation (`caps: []`) with a grid, belts, splitters, auto-bridges, miners, smelters, presses, integer power satisfaction, conservation and determinism tests.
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

In ordinary play you start and restart empty-handed with logistics view off. Pick a tool with a number key, the build dock or **Q** over an existing building or belt.

| Input | Action |
|---|---|
| **Left-click / Drag** | Place building or auto-route Quarry Apron belts (auto-turns 90° corners & auto-bridges rivers) |
| **Left-click the Core with empty hands** | Open or close live plate stock and intake controls |
| **Left-click a press with empty hands** | [Inspect plates, held shells and actual output](docs/STATUS.md#first-shell). |
| **Left-click a smelter with empty hands** | [Inspect ore, progress and waiting plates](docs/STATUS.md#smelter-inspection). The panel stays open while you build. |
| **Right-click / Drag** or **`X`** | Remove building |
| **Middle-drag** or **`WASD` / Arrows** | Pan camera |
| **Mouse Wheel** or **`+` / `-`** | Cursor-centered zoom |
| **`1`–`6`** or **Click Build Dock** | Select Belt / Splitter / Miner / Smelter / Wall / Press |
| **`Q`** | Copy the tool and direction under the pointer. Over the same type or empty terrain, put the tool away. |
| **`L`** or **Logistics** at the bottom of the last dock slot | Toggle logistics view with any tool or empty hands |
| **`R`** or the arrow above **Logistics** | Rotate placement direction |
| **`F`** | Mirror the miner, smelter or press preview to swap port lanes |
| **`Tab`** (Core and river tests only) | Switch seeds at the same camera position and zoom. Both keep their edits until you confirm a restart or quit. |
| **`F3`** | Open or close [Debug settings](#debug-settings). The simulation stops while the panel is open. |
| **`Space`** · **`M`** · **`Esc`** | Pause · Mute audio · Close the open panel, otherwise quit |

**Copying with Q.** Point at a belt, splitter, wall or any foundation tile of a miner, smelter or press. The preview keeps the direction and machine lane. The original keeps running with its stock and progress. Click elsewhere to build an empty copy. Q over the Core leaves your tool unchanged.

**Logistics view.** Select a belt (**1**) or splitter (**2**) to see belts and moving cargo behind machines before you click and throughout a drag. Pale chevrons show belt direction. Cyan arrows mark inputs and amber arrows mark outputs. A dark centre means the port is disconnected. A cyan centre on an amber arrow marks a direct handoff to another machine or the Core.

Turn the view on manually to keep it on across tool changes. If you turn it off while routing, it stays off even when switching between belts and splitters. Choose a different tool and return to belts or splitters to open it automatically again.

**Feeding two smelters.** Place the smelters first. Preview a splitter against one intake. A solid cyan arrow marks the direct connection. A hollow cyan arrow on the Y suggests where to bring ore in. Run a belt from the hollow amber exit to the other smelter. A single incoming belt sets the inlet even if you feed from another side. [See the two-smelter example](docs/STATUS.md#splitter-to-smelter).

**Placing a miner, smelter or press.** All three 2×2 previews snap to the nearest grid intersection. A blocked tile prevents placement and leaves the existing line and cargo untouched. Smelters and presses need four clear tiles. Feed iron ore to a smelter and iron plates to a press at the cyan inlet. Right-click any foundation tile to remove the whole machine, including its stock and work in progress.

**Feeding a smelter without a belt.** Aim the cyan intake at an iron miner’s amber outlet on the shared edge. If you see two hollow arrows, press **F**. Place the smelter when you see [one amber arrow with a cyan centre](docs/STATUS.md#direct-iron-transfer).

**Choosing a mining site.** Cover one to four tiles of iron or coal, with clear ground under the rest. Mixing resources blocks placement. Each matching tile adds [a quarter of the configured output](docs/machine-interaction.md#choose-miner-coverage). The power rating stays the same. Watch the crusher teeth to see when mining slows or stops.

**Starting a belt on a machine.** Press **1** and point at any foundation tile of a miner, smelter or press. Hold the left mouse button and drag out through the amber outlet before turning. If you start in the wrong direction, keep holding and move into line with the arrow.

**Reaching a belt behind a smelter.** With logistics view off, point at the belt’s ground tile. Structures in the way fade smoothly so you can see the outline and moving ore. Right-click to remove the outlined belt. Point at the smelter’s base to see the furnace solid again, with cyan arrows for incoming belts and amber for output.

## Debug settings

Press **F3** to [tune the factory](#balance) or [restart the game](#world-and-grid). Time stops while settings are open. Close settings with **F3** or **Esc** to resume play or stay paused if you were already paused. With no panel open, **Esc quits the game**. Quitting clears progress and restores the default settings.

### Build

**F3 → Build** changes prices for new construction immediately (1–60 plates per tool). Starter stock (0–240 plates) takes effect on the next confirmed restart. Changing it never adds plates to the current game. Spending down to zero can leave you dependent on deliveries or dismantling. **Reset balance** restores prices and starter stock too.

### Balance

On **Balance**, use **−** and **+** to tune the factory immediately. Plate intake uses the same controls as the Core. Changes survive restarts and apply to both seeds in diagnostic comparisons. Restarting replaces old stock with the chosen starter amount. **Reset balance** restores all defaults.

| Setting | Default | Choices |
|---|---|---|
| Belt speed (also bridges and splitters) | 60 items/min | 30, 60, 120, 180 or 240 |
| Miner output (full coverage) | 60 ore/min | 15, 30, 60 or 120 |
| Smelter output | 30 plates/min | 15, 30, 60 or 120 |
| Smelter buffer | 2 ore | 1–8 ore |
| Press output | 60 shells/min | 15, 30, 60 or 120 |
| Press buffer | 2 plates | 1–8 plates |
| Press draw | 12 MW | 1–24 MW |
| Core supply | 24 MW | 1–60 MW |
| Miner draw | 6 MW | 1–24 MW |
| Smelter draw | 6 MW | 1–24 MW |
| Plate limit | 120 | 0–9,999 plates or Unlimited |

Rates are capacities. Power shortages, empty inputs and blocked outputs can reduce production. Changing speed preserves cargo positions and progress through the current cycle. Lowering the buffer limit lets excess ore drain as the furnace works.

### World and grid

On **World**, **Global grid** toggles tile boundaries immediately. A gold outline shows the starting area around the Core. The grid setting survives restarts.

1. Click **Seed** and type digits to replace the number. **Backspace** removes the last digit. Use **−** and **+** to step the seed or change **Starting area**. Choose 9×9, 11×11, 13×13 or 15×15 tiles, including the 3×3 Core pad. **Defaults** resets the draft to seed 0 and 9×9.
2. Choose **Restart game** to review the warning. **Cancel** keeps your game and all progress. You can keep editing the draft or close the panel to discard it.
3. To start over, choose **Discard progress and restart**. This replaces the current game, even if the seed and size are unchanged. You start again with just the Core and wall. There is no way back to the previous factory.

Live grid and balance changes stay in effect either way.

Use **F3 → World** to try another seed in ordinary play. The seed sets the [Core site, iron and coal locations, ridges and river bends](docs/STATUS.md#generated-core-sites). Increase **Starting area** on the same seed to make more room around the Core. Only deposits that overlap the larger square move. The cliffs, river and world size stay the same.

In `--core-test`, `--river-test` and `--seed N`, confirming a restart clears both comparison layouts and starts ordinary play. **Tab** stops switching seeds.

## Optional Core diagnostics

The [simulation tests](sim/world_tests.blood) locate iron for each layout and build a line through two smelters to the Bastion gap at all four starting sizes. The [Core diagnostic](docs/STATUS.md#generated-core-sites) compares two 128×96 worlds with 9×9 starts.

<details>
<summary>Reproduce the placement test for debugging</summary>

Run `./factorytower --core-test`. Turn on **F3 → World → Global grid** to count tiles. Press **4** and place two east-facing smelters at the grid intersections below. Press **1** to drag a belt down-right from the second outlet to the gold marker at (67, 47). The belt stays empty without an ore supply.

- **Seed 0 · Seven flat belts.** The Core is at (56, 47). Aim at (60, 45) and (60, 48). Start the belt at (61, 47).
- **Seed 19 · Four flat belts.** Press **Tab**. The Core moves to (59, 47). Aim at (63, 45) and (63, 48). Start the belt at (64, 47).

Press **Tab** again to return to seed 0. Both sites keep their edits until you confirm a restart or quit.

</details>

## Reach the far bank on flat belts

Run `./factorytower --seed 19` for the **48×32 river diagnostic** and press **1**. Start in the **gap between the long yellow-topped wall on the left and the short section just above it**.

- **Seed 19 · Follow the gravel.** Drag down-right toward the river, turn down-left along the near bank, then turn down-right across the gravel. The belt stays flat all the way to the far bank. Going straight from the gap would build three steel spans.
- **Seed 0 · Go straight.** Press **Tab** and drag down-right from the same gap. The gravel lines up with the gap, so the belt stays flat without a turn.

## Compare the river bends

Run `./factorytower --river-test` to start at the eastern crossing on seed 1 in the quarry demo. Press **Tab** to compare it with the original crossing on seed 0. Each seed keeps its own belts until you confirm a restart or quit.

Press **1** and drag parallel to the starter bridge, first across moving water and then across the gravel ford. Look for three steel spans over water and a flat belt across gravel. Switch seeds and follow the banks again. See the [two routes](docs/STATUS.md#seeded-river-bend) for exact tiles.

Use `./factorytower --seed N` with an unsigned integer to start at a specific crossing. **Tab** compares it with seed 0, or with seed 1 if you start on 0. The bend and the position of the gravel ford can vary. Different seeds can give the same layout.

## Try the belt loops
Press **`1`** and drag a single belt path without branches. When the last belt sits beside the open start, it points back to the start automatically. Release there to finish the loop or keep dragging onto empty ground to extend the path. Moving back one tile during the same drag leaves the flow unchanged. To set the direction yourself, press **`R`** before clicking.

Try either of the [two approved routes](docs/STATUS.md#ordered-roadmap).

- **Lower left · 12 belts.** Trace a 4×3 rectangle on open ground. On one long side, detour between its two middle tiles. Step one tile outward, one across and one back in.
- **Quarry summit · 8 belts.** Find the ledge north of the Core in ordinary play. Drag along one row of the 4×2 top and back along the other. Look for four turns.

Only belts fit on top. The one-tile rim blocks placement, and you can start a separate belt at the base. Items cannot move between levels, so the top loop stays empty in normal play. Only the QA harness supplies cargo there. Right-click a belt to remove it.
