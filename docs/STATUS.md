<a id="factorytower--current-status--roadmap"></a>

# FactoryTower — Current Status

**[Open the visual roadmap](roadmap.html)** for the [next milestone](roadmap.html#next), [first playable run](roadmap.html#first-run), [later ideas](roadmap.html#later) and [approved work](roadmap.html#complete). Priorities can change with playtesting.

## Starting and restarting

**Generated opening approved · 2026-12-30.** Run `./factorytower` to start with a Central Core, Bastion Wall and [construction stock](#construction-stock) on seed 0. The 9×9 starting area surrounds the Core in a 128×96 world. [Build the factory yourself](../README.md#opening-quarry). The prebuilt 48×32 quarry remains a demo and QA reference.

[F3 → World](../README.md#world-and-grid) lets you edit the seed and starting area. **Restart game** asks for confirmation. **Discard progress and restart** replaces the current game with a fresh Core and wall. **Cancel** keeps all progress. Close the panel to discard the draft and restore the previous pause state.

## Logistics view

**[Logistics view approved in play](roadmap.html#network) · 2026-12-31.** Ordinary games start and restart empty-handed. Select a belt or splitter to see the network behind machines before and during a drag. **[L](../README.md#controls)** toggles the view independently.

## First shell

**[Ordnance Press approved](roadmap.html#first-shell) · 2027-01-02.** A 2×2 [press](../design/assets/ordnance-press.md) costs 12 iron plates. Feed its cyan inlet from a smelter directly or by belt. One plate becomes one shell in 60 ticks at full power. One default smelter supplies 30 plates/min, half the press’s 60 shells/min rating. The miner, smelter and press draw 6 + 6 + 12 MW, exactly the Core’s 24 MW.

The work light brightens halfway through the cycle. The inspector counts each shell when finished, including a shell held at the outlet. Like the smelter, it averages output since placement for the first minute and over the latest 60 seconds after that. Idle and blocked time count.

**Seed 0 leaves 19 plates and holds the tenth shell**

- Turn on the grid in F3. Aim **3** at the intersection which puts the miner’s northwest tile at (47, 40). Place a smelter with **4** at (49, 40). Keep the default east-facing lane throughout.
- With **1**, drag from (51, 40) to (52, 40). Place **6** at (53, 40). Drag **1** from (55, 40) to (56, 40), then down-left to (56, 41).
- Press **Q** over bare ground and click the press. When the three belts fill, look for **OUTPUT BLOCKED**, one shell held and eventually two plates waiting.
- Extend the line through (56, 42) to (56, 43). Stock falls to 17. The held shell leaves and the cycle starts moving again.

F3 → Balance adjusts the rate, plate buffer and draw. F3 → Build changes future prices. Right-clicking any press tile refunds the plates paid and sends real cargo, including a partially processed plate, to recovery. The Core still accepts only plates. Shells have no consumer yet.

## Smelter inspection

**[Live smelter inspection approved in play](roadmap.html#smelter-inspection) · 2027-01-02.** With empty hands, click any of the four foundation tiles to [inspect a smelter](machine-interaction.md#inspect-without-interrupting-play). The factory keeps running. The ore count includes the piece being smelted until the plate is finished.

**PRODUCTION** starts at **0 plates/min**. It averages this smelter’s output over the game time since placement, then over the last 60 seconds once a full minute has passed. The average includes idle and blocked time. Each plate counts when finished, even if it waits at the outlet. **Rated** shows the maximum at current settings.

**Three plates in 40.92 seconds give 4.4 plates/min**

- The panel rounds the average to the nearest tenth. While a plate waits during the first minute, the average falls as time passes.

**Seed 0 · One plate waits while the lower smelter keeps working**

- Build the [two-smelter line](#splitter-to-smelter). Run the plate belt south from (56, 39) to (56, 45). Leave the upper outlet at (56, 38) clear.
- Press **Q** over empty ground. Click the upper smelter at (54, 38) and wait for one finished plate.
- Press **1** and drag from the empty tile at (56, 38) south onto the existing belt. The panel stays open. **PLATES HELD** falls from **1 / 1** to **0 / 1** as the plate moves onto the belt.

**Controls over the pinned smelter panel · Approved 2027-01-02.** Keep the pointer over the panel and use **WASD**, keyboard zoom or a middle-button drag to follow the line. **R** and **F** still rotate and mirror the placement preview. The wheel, clicks and **Q** cannot act on the map beneath the panel. Release and press again to resume building or erasing after crossing the panel.

## Splitter to smelter

**[Splitter routing and preview approved in play · 2027-01-02](roadmap.html#splitter-intake).** The splitter preview now accounts for a touching smelter before you connect the ore belt. A single incoming belt or machine outlet takes priority over the suggested inlet. A full branch keeps its direction.

**Seed 0 · Both smelters run with the splitter facing west**

- Place east-facing smelters at (54, 40) and (54, 38). Preview a west-facing splitter at (53, 40). The adjacent smelter’s cyan arrow fills in. The west inlet and north exit stay hollow until their belts connect.
- Place the splitter. Run three belts east from the miner at (48, 40) to its west inlet. Turn the north branch east into the upper smelter.
- Leave the splitter in place and keep the plate outlets clear. At default rates, each smelter makes 30 plates/min. The combined belt carries 60 plates/min once the line settles.

## Copying with Q

**[Q shortcut approved in play](roadmap.html#copy-tool) · 2027-01-01.** Press **Q** over a different buildable type to select its [tool, direction and lane](machine-interaction.md#choose-a-tool-and-aim). The original stays in place and keeps working. A new copy starts empty. Press **Q** over the same type or empty terrain to clear your hand. The Core leaves the selection unchanged.

## Direct iron transfer

**[Direct connection preview approved in play](roadmap.html#direct-iron) · 2026-12-31.** Aim the smelter’s intake at an adjacent iron miner. At the shared edge, two hollow arrows mark different lanes. Press **F** to line them up. One amber arrow with a cyan centre means ore can pass directly into the smelter. The preview works with **L** on or off.

## Miner placement

**[2×2 miner approved in play](roadmap.html#miner) · 2026-12-31.** Press **3** and aim at a grid intersection. The preview shows the resource, [coverage and exact rate](machine-interaction.md#choose-miner-coverage). Cover one to four tiles of iron or coal and leave the rest on clear ground. **R** turns the single outlet and **F** moves it to the other lane. The [visible chute](../design/assets/miner-lanes.md) meets the belt on the lane marked by the amber arrow. The crusher teeth move with mining progress, slowing under reduced power and stopping when the output fills.

**Two iron tiles supply one smelter at default balance**

- Look for **Iron · 2/4 · 30/min**. The miner still needs 6 MW. At full power with an open belt, one ore leaves the outlet every two seconds.

## Smelter placement

**[2×2 smelter approved in play](roadmap.html#smelter) · 2026-12-31.** In ordinary play, **4** previews a 2×2 smelter centred on the nearest grid intersection. **R** turns the preview and **F** swaps lanes. The preview marks the ore intake in cyan and the opposite plate outlet in amber. Once built, the [painted chute](../design/assets/smelter-lanes.md) meets the belt in the selected lane. Turn on **L** to see both arrows again. [All four tiles](../sim/smelter.blood) share one inventory, work cycle and power draw. Removing any tile clears the whole machine. The prebuilt quarry keeps its original compact fixtures.

## Starting belts on machines

**[Belt starts at machine bases approved in play](roadmap.html#machine-base) · 2026-12-31.** Press **1** and point at the base of a miner or smelter. When the amber arrow appears, [drag from the machine’s base](../README.md#controls) along the arrow. A click leaves the machine, its stored items and work in progress intact. Moving sideways or backwards first lays nothing. Keep holding and move to the output side to start the belt.

**Seed 0 · The first plate reaches the Core**

- The [input check](../app/main.blood) starts on the miner’s outlet tile at (48, 40) and turns the ore belt south at (56, 40). A smelter centred on the intersection (56, 43) takes ore at (56, 42).
- Halfway through the batch, it clicks the working smelter and drags from the outlet across (56, 44) and (56, 45). The first plate reaches the Core six seconds after completion.

## Reaching a belt behind a smelter

**[Hidden belt repair approved in play](roadmap.html#hidden-belt) · 2026-12-31.** With logistics view off, structures covering the target fade automatically.

**Seed 0 · Only the intake belt should come out**

- Point at (56, 41) on the line above. Look for the belt outline and moving ore. Right-click once, then replace the belt with **1** and a left-click facing the smelter.
- Watch for ore entering the furnace again. Turn off logistics view and hover over the base at (56, 43) to see the solid smelter and its immediately connected belts.

## Core ports and recovery

**[Continuous belt connections approved in play](roadmap.html#core-ports) · 2027-01-01.** The steel apron runs at full width past the motor and into a [recessed bay](visual-direction.md#belt-connections) in the Core, miner or smelter. Ore and hot plates cross the threshold between the rails.

In ordinary play, the 3×3 Core has [three belt openings on each side](../design/assets/core-ports.md). Only iron plates enter stock. Ore and coal wait on their belts even with **Unlimited** selected.

**[Seed 0 · Approved in play 2 Jan 2027](roadmap.html#core-materials) · Stock rises from 8 to 9 while both raw lines stay full**

- The [three-port check](../app/main.blood) feeds plates, coal and iron ore into the south face at (55, 49), (56, 49) and (57, 49). At default rates the ninth plate enters on tick 3660. All three pieces on each raw belt end stay in place.
- Dismantle an ore belt holding three pieces. Those three pieces move to recovery. An outward belt can take them back out. Only the paid belt price returns to stock. Deliveries stay unchanged.

Remove a loaded belt, splitter or machine. Hover over the Core to see how much recovered cargo is waiting. Point a belt away from any port to release that cargo as space opens. The count disappears when the queue empties. Stored plates never come back out.

## Core plate stock

**[Plate storage and live intake controls approved in play](roadmap.html#plate-stock) · 2027-01-01.** Click the Core with empty hands to see stock and change the [plate limit](../README.md#balance) while the factory runs. The default limit is 120. **F3 → Balance** changes the same setting while play is stopped. Restart replenishes starter stock and keeps the limit.

**The fourth plate waits outside**

- Set the limit to **3** on an empty Core. The first three plates enter. The fourth stays on the belt until **+** raises the limit to 4.
- Lower the limit to **0**. All four stay in stock. Choose **Unlimited** to admit the next plate. Toggle it again to restore 0.

## Construction stock

**[Starter stock, costs and full refunds approved in play](roadmap.html#construction) · 2027-01-02.** The build dock shows what you can spend. [F3 → Build](../README.md#build) tunes starter plates and each tool’s price. The Core and wall are prebuilt. Dismantling the original wall returns nothing.

**Seed 0 · The first delivery brings stock to 26 plates**

- Start at 60. Use **3** for an east-facing miner at (47, 40) and **4** for a matching smelter at (49, 40). Check for a direct handoff. Stock falls to 36.
- Press **1** and run 11 belts from (51, 40) through (56, 40) to (56, 45). Stock falls to 25 and rises to 26 when the first plate reaches the Core.
- Pause with **Space** while the last belt holds one plate. Right-click it. Stock rises to 27 and recovery shows 1. The delivery count stays at 1.

The [generated-site check](../sim/construction_tests.blood) also builds from the southern deposit on nine seeds at all four starting sizes. The dedicated intake and throughput fixtures retain free construction and zero initial plates to isolate deliveries.

## Repairing the last belt

**[Seed 0 · Existing cues approved in play](roadmap.html#repair) · 2027-01-02.** Both backed-up lines showed **1× blocked** and eventually **0/min**. Each smelter held one plate. Logistics view and the Core inspector were enough to tell the two causes apart. Press **L** to see the connection, then click the Core with empty hands while the game runs.

**Missing belt · 30 plates on ten belts**

- The cyan intake arrow was absent and the Core showed **ACCEPTING PLATES**. Replacing the southbound belt at (56, 45) spent the refund, taking stock from 27 to 26. The next delivery brought it back to 27. Recovery stayed at 1.

**Full Core · 33 plates on eleven belts**

- The cyan arrow was present and the Core showed **FULL · PLATE WAITING**. Raising the limit from 26 to 27 admitted one plate. The line filled again until the limit was raised to 120.

## Ore queue at the smelter

**[Seed 0 · Existing cues approved in play](roadmap.html#ore-queue) · 2027-01-02.** The smelter’s status, cycle bar and held plate made the stop and restart clear while the 60-second rate caught up. Keep these cues.

A miner covering four iron tiles at (47, 40) fed one east-facing smelter at (53, 40) over four belts. Seven more ran east to (56, 40) and south to the last belt at (56, 45), beside the Core. The Core had room throughout.

**Working · 30 plates/min**

- With 12 ore on the belts and 2/2 in the smelter, the inspector showed **SMELTING**. The cycle finished every two seconds.

**Outlet missing · 1/1 plate held**

- Removing the first output belt at (55, 40) let the current cycle finish. **OUTPUT BLOCKED** appeared with the cycle at 0%. Nine plates farther along still reached the Core. Production over the last minute initially read 30/min, then 15/min after 30 seconds and 0/min after 60.

**Repaired · 30 plates delivered in a full minute of steady work**

- Replacing the belt released the held plate on the next tick. **SMELTING** and the moving cycle bar returned while the rate still read 0/min. The next plate finished two seconds after repair. The released plate reached the Core 21 seconds after leaving the smelter.

## Sharing a belt with a smelter

**[Seed 0 · Approved 2 Jan 2027](roadmap.html#shared-belt) · The lower plate joins the belt six seconds sooner**

- Connect the [two-smelter line](#splitter-to-smelter) to the Core with a southbound belt from (56, 38) to (56, 45). Run at default rates for two minutes. Set the Core limit to **0** for one minute, then choose **Unlimited**.
- At (56, 40), the upper belt used to take seven openings before the lower smelter released its plate on tick 421. In the [replay](../sim/world_tests.blood), the upper belt takes tick 1 and the lower smelter takes tick 61.
- They alternate for all 60 openings in the first minute. The Core receives 60 plates, raising stock from 82 to 142.

## Two-smelter flow

**[Production card approved in play](roadmap.html#production-card) · 2026-12-31.** The top-left **IRON PLATE** card counts plates as smelters finish them, even if they wait at the outlet. During the first minute it shows the count and elapsed time since the game started. After that it shows completions in the last 60 seconds of game time (3,600 ticks). The live status shows what the smelters are doing now. **Made** tracks the total for this game.

Pausing freezes the [production history](../sim/minute.blood). Removing a smelter or changing F3 balance settings leaves its completed plates in the count until each is 60 seconds old.

**[Hover readings approved in play](roadmap.html#hover-readings) · 2026-12-31.** Hover over a belt for **EXIT**, the count of items that crossed its exit, grouped by material (iron ore, plates or coal). **BOTH EXITS** combines the two splitter arms. **WORKING** shows the percentage of game time a smelter spent working.

The [simulation](../sim/minute.blood) starts each reading at placement. Turning a belt starts a fresh reading for that tile. During the first minute, the panel shows elapsed time and actual counts without projecting a rate. Then it shows the latest 60 seconds (3,600 ticks). Pausing freezes the readings. F3 balance changes preserve their history.

**Seed 0 · Half the production at the same belt capacity**

- In the [two-smelter test](../sim/flow_tests.blood), lower the miner from 60 to 30 ore/min. Once flow settles, the merged belt passes 30 plates in 60 seconds. Its capacity stays at 60/min. Each smelter works for 1,800 ticks (50%).
- The card holds at **30/min** even when both smelters briefly show idle between batches.

**[Approved routing and furnace activity](roadmap.html#logistics) · 2026-12-31.** Plates enter the merge from the belt that delivered them. Furnace glow tracks work through the tick that finishes each plate. The splitter sends ore to the correct branch.

**Steady splitter motion approved in play · 2026-12-31.** Ore travels at belt speed through an open, belt-fed splitter, straight ahead or around the turn. When neither exit can accept it, the ore waits at the centre until space opens.

**[Denser belts approved in play](roadmap.html#dense-belts) · 2026-12-31.** At default speed, cargo takes three seconds per tile through straights, turns and machine ports. Hover over a belt to see its current count by material. Pieces past the splitter fork keep their chosen arm even if its exit closes.

- **Full feed, 60/min.** Each ordinary tile holds up to three items. Centres stay 80 units apart along the path at full flow and in a packed queue.
- **Even half feed, 30/min.** Centres stay 160 units apart at the same speed. The [six-tile bend tests](../sim/pitch_tests.blood) count nine pieces instead of 18 after warm-up.
- **Two smelters, 60 plates/min.** The [seed 0 tests](../sim/flow_tests.blood) start with both branches connected or add the upper input just before tick 1,440. In the [second minute](simulation-research.md#42-logistics-checks) both smelters work every tick, each makes 30 plates and the Core receives one per second.

## Factory balance

Open [F3 → Balance](../README.md#balance) to tune transport capacity, miner and smelter rates, Core supply, each machine’s power draw and the smelter input buffer. Balance and **Global grid** changes take effect immediately, survive restarts and reset on quit.

## Generated Core sites

The seed selects a Core site in columns 56–59 on row 47. The starting square includes the protected 3×3 Core pad and three to six clear tiles on each side. With the grid on, a gold outline marks its boundary. The opening camera keeps the clearing and both iron deposits clear of the HUD, including after a restart at 1024×600.

The [terrain generator](../sim/terrain.blood) places two 3×3 iron deposits and one 3×3 coal deposit at seed-dependent locations. All three have flat belt routes to the Core. Increasing the starting area moves any overlapping deposit as a whole and leaves the rest of the landscape intact. The [debug panel](../app/settings.blood) and headless tests share the same [world settings](../sim/settings.blood).

Ridges and outcrops break up the building space beyond the quarry in all four directions. The three-tile-wide river winds from the north edge to the south edge. The ford spans rows 45–50 or 49–54. Even seeds with the same Core site and crossing can have different river bends farther away. The ledge stays at (52, 35) and the central Bastion gap at (67, 47).

Across 124 seeds and all four starting sizes, the [terrain tests](../sim/settings_tests.blood) check the clear opening, connect miners on all three deposits to the Core with flat belts and test placement beyond the old quarry in all four directions.

The [production test](../sim/world_tests.blood) uses the southeast corner of the northwest iron deposit for each layout. It builds a bridge-free line through two smelters to the Bastion gap, then back to the Core. It checks placement on seeds 0–36 at all four sizes and measures flow on all 37 seeds at 9×9 and seeds 0–3 at each larger size. At default balance it expects five plates per smelter and ten through the gap in the 10 seconds after startup. The miner and smelters draw 18 of the Core’s 24 MW.

**Enemy routes remain unverified.** The belt tests cover factory supply. They do not establish that enemies can reach the Core from every eastern spawn through the ford and Bastion. Waves and guns are still unbuilt.

**Ground and river approved in play · 2026-12-31.** The renderer blends the [alpine artwork](../design/assets/alpine-terrain.md) into broader patches of grass, soil and ochre scree. Softer banks frame a band of gravel that crosses the turquoise river from bank to bank. The ford and bridge tiles are unchanged. Some rocks and grass tufts still repeat at low zoom, and some bends follow the grid.

**Raised quarry corner approved in play · 2026-12-31.** At the front corner of the 4×2 ledge, the [renderer](../app/gpu25d.c) draws exposed rock from the summit edge to the foot using the same slopes the [engine](../app/engine.blood) uses to select the tile under the cursor. Placement rules are unchanged. Belts fit on the summit and the first flat tile below. The one-tile rim blocks them.

**Straight east-facing ridge approved in play · 2026-12-31.** The [renderer](../app/gpu25d.c) draws a continuous face along runs of at least three cliff tiles with rock immediately west and flat ground immediately east. Placement rules are unchanged. On seed 0, [four belts fit beside the ridge](roadmap.html#east-ridge) in column 44 from row 38 to 41. The rock in column 43 blocks placement. One pale slab looks stretched at maximum zoom.

**Straight south-facing ridge approved in play · 2026-12-31.** The [engine](../app/engine.blood) keeps trees off straight runs of at least three cliff tiles with rock immediately north and flat ground immediately south. The [renderer](../app/gpu25d.c) draws a sunlit face down to the first flat row. Placement rules are unchanged. On seed 0, the [five-belt run](roadmap.html#south-ridge) follows row 35 from column 44 to 48. The rock in row 34 blocks placement.

**Quarry ledge base approved in play · 2026-12-31.** On [seed 0 above and right of the Core](roadmap.html#ledge-base), the fixed 4×2 ledge now has fallen stones and a shadow that follows the uneven base around the rounded front corner. Belt placement is unchanged. The [GPU check](../app/main.blood) looks for a straight seam along the sunlit face.

**Ridge bases approved in play · 2026-12-31.** On [seed 0 by the river](roadmap.html#river-cliff), the stepped cliff met the ground in straight dark lines. The [renderer](../app/gpu25d.c) now breaks up the edge with loose stones and shadows that follow the rock. The [engine](../app/engine.blood) limits trees to shelves wide enough for their roots. The first flat strip remains buildable.

**Outside ridge corners approved in play · 2026-12-31.** Where both straight faces qualify and share an end tile, the [renderer](../app/gpu25d.c) carries the sunlit south face into the shaded east face. Placement is unchanged. The [turns above iron on seed 12 and near coal on seed 1](roadmap.html#outside-corner) take nine and ten belts respectively. Similar bands of rock repeat on large tips.

Short runs, narrow spurs and other ridge orientations still use the existing [painted outcrops](../design/assets/alpine-outcrops.md). On seed 0, the [tip beside starting iron](roadmap.html#short-tip) at (43, 41) has a two-tile south face, below the three-tile minimum.

Across the ford, copper and crystal use warm and cool tints of the iron artwork. The [approved quarry](visual-direction.md#generated-terrain-in-play) remains the standard for ordinary play across seeds and zoom levels.

The [Core diagnostic](../README.md#optional-core-diagnostics) compares generated worlds on seeds 0 and 19 at 9×9, hides the production panels and marks the gap in the wall. The river comparisons below use the 48×32 demo and its original coordinates. In either comparison, confirming **Restart game** clears both layouts and starts ordinary play.

## Moving ford

**Approved in play · 2026-12-30.** Run `./factorytower --seed 19` and press **1**. Reach the far bank on flat belts. Start in the **gap between the long yellow-topped wall on the left and the short section just above it**.

- **Seed 19 · A flat detour.** Drag down-right toward the river, down-left along the near bank and down-right across the gravel. Going straight from the gap would build three steel spans.
- **Seed 0 · A flat straight line.** Press **Tab** and drag down-right from the same gap across the gravel. Press **Tab** again to see the detour you built.

Seed 19 keeps seed 1’s bend and shifts the gravel four rows downstream, from rows 13–18 to 17–22. The approved crossings on seeds 0 and 1 are unchanged.

## Seeded river bend

**Approved in play · 2026-12-30.** Run `./factorytower --river-test` to start at the bend on seed 1. Press **Tab** to switch to the approved crossing on seed 0 and back. The camera stays put. Each factory keeps its own belts until you confirm a restart or quit. Only the visible factory runs.

On seed 1, press **1** and drag down-right, parallel to the starter bridge.

- **Three steel spans over deep water.** Drag from (32, 12) to (36, 12). The spans shift one tile east compared with seed 0.
- **Five flat belts across gravel.** Drag from (33, 15) to (37, 15). The ford shifts two tiles east.

`./factorytower --seed N` opens the river test on the chosen unsigned integer seed. Its comparison seed is 0, or 1 when starting on 0. The bend varies within rows 12–20 and the ford occupies rows 13–18 or 17–22. Layouts repeat. In this diagnostic the rest of the 48×32 quarry stays fixed.

## Eastern crossing

**Approved · 2026-12-30.** Run `./factorytower --seed 0` to see the original crossing with the demo’s steel bridge. Look for moving turquoise water and the stony ford below it. Press **1** for belts. Drag down-right from bank to bank, parallel to the bridge, once on each route.

- **Three steel spans over deep water.** One tile down-left from the starter crossing, drag from (31, 12) to (35, 12). Only the middle three tiles bridge.
- **Five ordinary belts across the ford.** Four tiles down-left from the starter crossing, drag from (31, 15) to (35, 15). The whole line stays flat, aligned with the gap in the Bastion Wall at (27, 15).

## Opening quarry and HUD approved · 2026-12-30

After seeing the [opening view](../design/renders/quarry.png) at 1280×720, the user approved the visual direction, machinery scale, live belt art and HUD styling (D-024). The [eight starter sprites](../design/assets/starter-kit-review.html) are also approved.

### Fixes verified in game

- **Splitter orientation.** The [brass Y](../design/assets/quarry-junctions.md) matches both outputs in all four rotations, in the placement preview and after placement.
- **Chimney smoke.** Smoke rises from both stack openings even when the smelter is mirrored.
- **Dock clearance.** At 1280×720 the build dock clears the outgoing conveyor, including the two tiles it previously covered.

### Reading the prebuilt demo

- **Production rate.** At default rates the two furnaces can make 60 plates/min. When their outlets fill, the live status shows the blockage. The [production card](#two-smelter-flow) reaches zero after a full minute without a new plate.
- **Open output belt.** The line ends at (25, 12) without a consumer. When the belt fills, both smelters eventually stop. Route plates back to the Core to clear the backlog.
- **Zone 1 ledge.** The eight tiles on top (`x=12..15`, `y=3..4`) accept belts only. A one-tile cliff border blocks all 16 perimeter tiles of the 6×4 rectangle (`x=11..16`, `y=2..5`), including the corners. The ground at `y=6` is usable. Items cannot move between levels.
- **Terrain.** The river, gravel banks and ford follow the same tiles that determine bridge placement. Most ground and distant cliffs come from a [painted backdrop](../assets/sprites/terrain_zone1.jpg). Check the placement preview near painted cliffs.

## What is implemented

### Deterministic simulation

[Pure Blood simulation](../sim/) (`caps: []`) runs at 60 ticks per second with 240 units per tile. At [default balance](../sim/balance.blood), Tier 1 belts advance 4/3 units per tick and can carry 60 items/min. One 60/min miner and two 30/min smelters draw 6 MW each from a 24 MW Core. The [simulation tests](../sim/world_tests.blood) cover iron and coal mining, splitting, smelting, river crossings, power scaling, backpressure, conservation and determinism.

### Native Vulkan 2.5D engine

- The [renderer](../app/gpu25d.c) loads custom sprites as straight-alpha RGBA PNGs and builds alpha-weighted mipmaps. The [engine](../app/engine.blood) layers cargo, shadows, furnace spill, Core glow, smoke and cooling plates. SDL3 supplies industrial sound effects and ambient audio.
- The FreeType HUD includes grid power, a brownout warning, plate production, a hover inspector and a six-slot dock. Placement previews show a proximity grid, cyan inputs and amber outputs.
- Drag belts around corners and across rivers to build automatic bridges. The [controls](../README.md#controls) include cursor-centered zoom (0.45×–2.20×, down to 0.42× in windows under 675 pixels tall), pan, rotate, removal, pause and mute. The project's Hyprland rule opens a centered 1280×720 floating window.
- [Engine tests](../app/engine_tests.blood) cover projection, routing, cursor zoom, dock hit-testing, belt handoffs, bridge placement and terrain landmarks.

## Opening scene QA

Run [`./scripts/qa_verify.sh`](../scripts/qa_verify.sh) and inspect all four sheets and the clip (D-022). The prebuilt quarry supplies the transport checks and gameplay clip.

- **Generated scenery** — inspect [ordinary play](../design/qa/sheet_play.png) at launch on seed 0, on seed 19 with a 15×15 start, at minimum zoom and with a miner on iron at 1.5×. The sheet stops at the miner. [Judge the scenery in play](visual-direction.md#generated-terrain-in-play) and follow a first plate out of the smelter.
- **Smelter inspection** — compare `ux_inspect_working.png`, `ux_inspect_waiting.png`, `ux_inspect_building.png` and `ux_inspect_connected.png`. Follow the upper smelter’s plate onto the belt. Check the compact readings at 400×600 in `ux_inspect_narrow.png`.
- **Construction** — compare the paid line and refund in `ux_build_paid.png` and `ux_build_refund.png`. Check the F3 prices in `ux_build_settings.png` and a blocked 13-plate purchase with 1 plate left in `ux_build_short.png`.
- **Core stock** — compare `ux_stock_empty.png`, `ux_stock_waiting.png` and `ux_stock_raised.png` in the QA output. Follow the fourth plate at the centre of the left face. Check the same panel at 400×600 in `ux_stock_narrow.png`.
- **Ordinary play** — compare [launch](../design/qa/10_launch.png), [World settings](../design/qa/10_settings.png), the [restart warning](../design/qa/10_restart_confirm.png) and the [new starting area](../design/qa/10_restarted_grid.png). The harness places a smelter on seed 0, checks that Cancel preserves it, then confirms a restart on seed 1001 with a 15×15 starting area. The grid stays on and the smelter is gone.
- **Balance** — compare the [tuned demo](../design/qa/11_balance_rates.png) with [Balance after restart](../design/qa/11_balance.png) and the [Core inspector](../design/qa/11_balance_restarted.png). The harness checks that both diagnostic layouts use the tuned 23 MW supply, then restarts and lowers it to 22 MW. In the separate [400×600 view](../design/qa/11_balance_narrow.png), check that the Core inspector fits below both production cards after restart and shows 23 MW.
- [World sheet](../design/qa/sheet_world.png) — inspect the demo factory, western Core, eastern river and overview for gaps, seams and stretched cliffs.
- **Eastern crossing** — compare `05_crossings_before.png` and `06_crossings_after.png` in the QA output. The harness checks water motion at tile centers and drags both belts using pointer input. The playtest checks whether you can predict the spans by sight.
- **Seeded bend** — automated QA passed on both seeds. Compare the before and after shots for `07_seed_1` and `07_seed_0`. The harness checks water motion, visible gravel, span positions and a returning bridge after two Tab switches.
- **Moving ford** — compare the before and after shots for `08_seed_19` and `08_seed_0` with `08_seed_19_direct`. The harness checks both flat routes, the three spans on the direct crossing and belt persistence after switching seeds.
- **Core placement and switching** — inspect the `_before`, `_pad` and `_after` shots for `09_core_0` and `09_core_19` for the blocked pad corner, both smelters and a continuous belt to the gap. Check that each build survives switching sites. Compare the [paused overview](../design/qa/09_core_overview_paused.png) with the 400×600 views. The seed and **Tab** hint should fit both [while running](../design/qa/09_core_narrow_running.png) and [while paused](../design/qa/09_core_narrow_paused.png).
- [Belt sheet](../design/qa/sheet_belts.png) — compare cargo on straight sections, turns, splitters and bridges during motion and under backpressure.
- [Interaction sheet](../design/qa/sheet_ux.png) — inspect valid and invalid previews, drag routing, automatic bridging and the brownout alert.
- **Quarry ledge** — check the preview after zooming (`ux_06_plateau_ghost.png`) and the summit loop above the separate belt at the base (`ux_07_plateau_belts.png`). Only the QA harness supplies ore on top. Compare the suggested turn in the last gap (`ux_08_plateau_last.png`) with the blocked cliff preview (`ux_09_plateau_side.png`).
- **Demo miner hover** — the [QA harness](../app/main.blood) sends pointer input to (10, 9) in the prebuilt quarry. It checks visibility, selection of the miner and mined ore on (11, 9) or (12, 9). Inspect `design/qa/ux_05_miner_hover.png` for the QUARRY MINER panel and crushing cycle.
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
