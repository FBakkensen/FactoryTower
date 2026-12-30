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
  - **Logistics:** Heavy bolted steel **Roller-Troughs** (Tier 1–2) upgrading into sleek ceramic & cyan **Mag-Track Pallet Rails** (Tier 3), crossing gorges on steel truss bridges. *(See `design/diagrams/logistics-visual-compare.html`.)*
  - **Fortifications:** Angled, sloped ferro-steel & concrete stepped bastion walls with integrated turret platforms.
  - **Enemies:** Autonomous mechanical threats (quadrupedal siege-mechs, tracked assault drones, heavy walkers) — exact roster still to be designed in Step 6.

---

## Camera, 90° Grid & 2.5D Isometric Sprite Engine (D-009, D-020)

- **Rendering Pipeline (Contender B Winner — D-020):** Native GPU-accelerated **2.5D Isometric Sprite Engine** (`wgpu-native` + `SDL3`) inspired by Factorio — 100% custom agent-generated, cleanly matted RGBA PNG building/belt/prop sprites composited over rich custom `2A + 2B` Alpine-Canyon terrain, layered with dynamic directional cast shadows, additive molten-orange & cyan light spill, animated rising smoke/particles, and crisp FreeType HUD typography. *(Zero downloaded stock packs.)*
- **Logical Grid:** Strict **90° orthogonal tile grid** (`x, y, elevation`) projected at a locked crisp 2.5D isometric camera angle so factory alignment, mirroring, exact ratio layouts, and late-game blueprinting feel fast and snappy.
- **Building Scale Contrast:** Slim `1×1` Roller-Troughs, Splitters, and Walls paired with monumental `2×2` Miners / Blast Smelters / Assemblers / Turrets and a `3×3` Central Core.
- **Automatic Bridges:** Dragging a Roller-Trough across a river gorge automatically places Steel Truss Auto-Bridge tiles without breaking build flow.
- **Zoom Readability (`Scale 1 → Scale 3`):**
  - **Close-up (Scale 1):** Razor-sharp 1:1 custom industrial detail (rivets, chipped ochre paint, glowing grated fireboxes, spinning rollers, hot→cooled iron plates).
  - **Zoomed-out (Scale 3):** Smooth GPU sprite mipmapping, crisp silhouette contrast, vivid turquoise river barriers, and glowing combat/power effects keep huge megabases legible at a glance.

## HUD Philosophy (Ultra-Clean Default)
- **Default Viewport:** Keep the screen open and atmospheric — permanent HUD is limited to essential vitals (**Grid Power & Capacitors**, **Wave status/timer**, and the **compact bottom build dock**).
- **On-Demand Details:** Exact ratio cards (`items/min`, power draw, sync status), resource rates, and zone expansion details surface only on **hover or click** (exact hover vs. click interaction to be tuned in prototype, optionally paired with an `Alt`-style factory-wide overlay toggle).
- **Reference Mockups:** `design/diagrams/playable-hud-mockup.html` and `design/diagrams/realistic-hud-overlay.html`.
