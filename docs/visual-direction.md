# Visual Direction

## North Star: Grounded Near-Future Heavy Industrial

Our visual style blends the best qualities of **Concept 2A (Alpine Frontier)** and **Concept 2B (Canyon Ironworks)** — hitting the grounded middle ground between overly vintage/muddy steampunk (`1C`) and overly sterile/monochrome lunar sci-fi (`1D`).

### From 2A (Alpine Frontier) — World & Machinery
- **Reference:** `design/concepts/02a-alpine-frontier-industrial.jpg`
- Rugged, utilitarian near-future steel machinery with weathered gunmetal, ochre-yellow, and slate-blue armor panels.
- Glowing furnace doors, heavy bolted ferro-steel bastion walls, and mechanical punch.
- Strong vertical layering: terraced rock cliffs, multi-level trestle bridges crossing over lower tracks, elevated overlooks.

### From 2B (Canyon Ironworks) — Readability & Pop
- **Reference:** `design/concepts/02b-canyon-ironworks-gorge.jpg`
- Crisp daylight lighting and strong **figure-vs-ground separation** (nothing looks flat, foggy, or washed out).
- Vivid natural landmarks (like a turquoise river gorge) that immediately separate *"safe factory floor"* from *"frontline defense"*.
- Chunkier, cleaner silhouettes that stay readable for hours of gameplay and scale cleanly when zoomed out.

### Multi-Biome Potential
Both **Alpine Pass (2A)** and **Canyon Gorge (2B)** work naturally as distinct biomes/maps in the same game, sharing one unified building and logistics visual language.

---

## Originality & Anti-Clone Rules

To avoid looking like a Factorio copy (both for strong original identity and clean IP/copyright separation):

- **NO** flat grey rubber conveyor belts with yellow chevron arrows.
- **NO** ribbed grey concrete Factorio-style walls.
- **NO** rusty ochre Mars-desert + brown insectoid biter swarm combination.
- **INSTEAD:**
  - **Logistics:** The [outdoor quarry steel-apron conveyor](../design/assets/belt-opt1-apron.jpg) is the Tier 1 reference. Keep the dark pans and ochre supports readable underneath the cargo. Later tiers can progress to ceramic and cyan mag-track rails.
  - **Fortifications:** Angled, sloped ferro-steel & concrete stepped bastion walls with integrated turret platforms.
  - **Enemies:** Autonomous mechanical threats (quadrupedal siege-mechs, tracked assault drones, heavy walkers) — exact roster still to be designed in Step 6.

---

## Camera, 90° Grid & 2.5D Isometric Sprite Engine (D-009, D-020)

- **Rendering pipeline (D-020).** The native Vulkan engine (`wgpu-native` + `SDL3`) composites custom straight-alpha RGBA PNG sprites over Alpine-Canyon terrain. The engine adds directional cast shadows, molten-orange and cyan light spill, rising smoke and FreeType HUD text.
- **Logical Grid:** Strict **90° orthogonal tile grid** (`x, y, elevation`) projected at a locked crisp 2.5D isometric camera angle so factory alignment, mirroring, exact ratio layouts, and late-game blueprinting feel fast and snappy.
- **Plateau edges.** Reserve a fixed width in whole tiles for the blocked cliff border, including corners. The Zone 1 ledge uses one tile. Use the same projected tiles for the rock faces, grid, cursor and placement preview. Moving or resizing the plateau should keep every usable tile visible and selectable without special offsets.
- **Visual scale.** Keep apron conveyors, turns, splitters and walls low beside the wider miner and tall blast smelters. The design targets are `1×1` for logistics and walls, `2×2` for miners, blast smelters, assemblers and turrets, and `3×3` for the Central Core.
- **Quarry miner.** In all eight orientations, the amber arrow in the preview and logistics view should mark the [actual output lane](../design/assets/miner-lanes.md). At normal zoom with logistics view off, a front-facing chute should meet the belt on that lane. When the outlet faces away, the miner hides the chute and both visible walls stay closed. The teeth of the crusher drums should visibly turn with [mining progress](machine-interaction.md#choose-miner-coverage) and stand still when work stops.
- **Automatic bridges.** Dragging an apron conveyor across a river places steel truss bridge tiles.
- **Zoom Readability (`Scale 1 → Scale 3`):**
  - **Close-up (Scale 1):** Razor-sharp 1:1 custom industrial detail (rivets, chipped ochre paint, glowing grated fireboxes, spinning rollers, hot→cooled iron plates).
  - **Zoomed-out (Scale 3):** Smooth GPU sprite mipmapping, crisp silhouette contrast, vivid turquoise river barriers, and glowing combat/power effects keep huge megabases legible at a glance.

### Belt connections

**[Approved in play](roadmap.html#core-ports) · 2027-01-01.** Use the continuous belt connections at the Core, miner and smelter as the reference for future belt openings.

Build each bay into the wall around it. The [Core](../design/assets/core-ports.md) has three bays per side. The [miner and smelter](../design/assets/shared-ports.md) use the same steel framing on their selected lanes. Leave room for the belt motor outside the frame. Carry the apron at full width across the landing and into shadow, with both rails aligned and one set of supports.

Check at normal and close zoom with logistics view off.

- **Core.** Connect three straight belts to each visible face. Check that each deck runs inside its own bay. Then join the outer ports with a U and leave the middle landing empty.
- **Miner and smelter.** Watch ore leave the miner and enter the furnace. Turn the smelter to see a hot plate emerge. Follow the cargo across each threshold, first with straight belts and then with a turntable against the outlet. The frame should hide the edges of cargo as it passes inside.

## Art workflow (D-024, D-025)

The main agent only coordinates with the user, directs the work and verifies the results. Delegate all execution to Codex `gpt-6.3-astra` subagents. Each subagent does its own work without further delegation.

1. **Review the existing kit in game first.** Compare one small playable scene at normal zoom with the [approved blast smelter](../design/assets/hero-smelter-concept.jpg) and [two-smelter study](../design/renders/compare-B-25d-sprites.png). Keep assets that fit. Identify a visible mismatch in the scene before regenerating anything.
2. **Change one piece at a time.** Codex `gpt-6.3-astra` art subagents use ChatGPT’s built-in image generation for all new artwork and visual edits. Never use Gemini, a separate paid image API or stock assets. If the required model or image tool is unavailable, tell the user and do not substitute another.
3. **Keep the source and export together in the project.** The art subagent prepares and exports the runtime sprite in Codex. Save the original, reference, exact prompt and export command as in the [miner](../design/assets/quarry-crusher.md) and [junctions](../design/assets/quarry-junctions.md). Use the [approved steel apron](../design/assets/belt-opt1-apron.jpg) for conveyor materials, wear and lighting.
4. **Verify in the same scene.** Compare the replacement with its neighbors at gameplay zoom, both still and moving. The main agent verifies the actual engine captures and gameplay clip. Get visual approval before expanding the kit.

## Opening scene review

The user approved the [opening quarry](../design/renders/quarry.png) at 1280×720 for its visual direction, scale, live belt art and HUD styling. Visual QA confirmed that all four splitter previews and placed splitters show both outputs, smoke starts at the chimney mouths even on mirrored smelters and the build dock clears the entire outgoing belt.

Use the [two-smelter study](../design/renders/compare-B-25d-sprites.png) and [eight-sprite kit](../design/assets/starter-kit-review.html) as references for material and lighting. Keep these details readable at gameplay zoom.

- Follow the ore from the [quarry miner](../design/assets/quarry-crusher.png) through the splitter to both furnaces. The hopper, toothed drums and discharge chute should distinguish the miner from the twin-stack smelters even at normal zoom.
- Look for a flush circular deck at a [90° turn](../design/assets/quarry-turn.png) and a brass Y on the [dual splitter](../design/assets/quarry-splitter.png). Both should sit level with the straight apron. Check that ore remains visible across the joints when moving and backed up.
- **Quarry demo.** Use the [prebuilt factory on the world sheet](../design/qa/sheet_world.png) to check contact shadows and belt connections in motion. [Ordinary play](../README.md#opening-quarry) starts with just the Core and wall.
- **Eastern crossing · Approved.** Use `./factorytower --seed 0` to see the demo bridge. Keep [both belt routes](STATUS.md#eastern-crossing) readable before placement. Moving turquoise water marks the tiles that need steel spans. Exposed gravel marks the ford where belts stay flat.
- **Zone 1 ledge.** The taller rock, 4×2 top and [belt routing around both loops](STATUS.md#ordered-roadmap) are approved. Check the turns at gameplay zoom. The final turn should join the first belt cleanly on the irregular 12-tile loop at the lower left, and all four turns should be visible on the 8-tile summit loop.
- Use dark translucent panels with restrained amber accents. Hover over the miner and a smelter, place a building and trigger an overload. The cycle, status text and selected tool should stay legible without hiding the flow of items.

## Generated terrain in play

The [approved quarry](../design/renders/quarry.png) sets the visual standard for every generated opening, including the bare Core and wall. Compare the [alpine ground and details](../design/assets/alpine-terrain.md) with that scene at 1280×720. Use the ordinary start and **F3 → World** to try different seeds. The river and Core comparisons use diagnostic cameras.

- **At normal zoom**, look for sunlit rock, natural patches of grass and gravel, and shadows that anchor the machinery. With the global grid off, distinguish iron from coal and see where a miner will fit.
- **Zoom out and pan** from the Core to the river, then follow it beyond the quarry in both directions. Check cliff depth, turquoise water and the gravel crossing. Look for repeated rock silhouettes, seams or patches that slide as the camera moves.
- **Zoom in and build** a miner, belts and a smelter. Check that the deposit matches the mineable tiles and that scenery leaves the moving ore and first plate visible.

Inspect `sheet_play.png` alongside the prebuilt transport scene under D-022. Record where the live view matches or falls short of the quarry. Captures and test counts alone cannot answer that question.

## HUD Philosophy (Ultra-Clean Default)
- **Opening view.** Keep grid power and the instantaneous plate estimate in the upper left and the compact build dock at the bottom. Leave room for capacitor and wave status as combat arrives.
- **On demand.** Show the selected machine’s rate, power draw and cycle on hover. Keep the inspector in the upper right and use a thin leader line to identify the machine.
- **Reference Mockups:** `design/diagrams/playable-hud-mockup.html` and `design/diagrams/realistic-hud-overlay.html`.
