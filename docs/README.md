# FactoryTower — Design & Spec Docs

> Working specification for a Factorio + Tower Defense hybrid built in **Blood**, developed visually one step at a time.

**[Open the visual roadmap](roadmap.html)** · [Next milestone](roadmap.html#next) · [First playable](roadmap.html#first-run) · [Later](roadmap.html#later) · [Approved work](roadmap.html#complete)

Use the roadmap for current priorities and [status](STATUS.md) for what works in game. The [roadmap workflow](../AGENTS.md#living-roadmap-d-028) keeps proposals open to change after each playtest.

## Current Progress

- **Built.** The [native Blood architecture](tech-notes.md#native-blood-architecture-settled--d-016-d-020) supports the deterministic simulation (Milestone 0) and live 2.5D engine, build tools and visual QA (Milestone 1.0). [Isometric sprites](visual-direction.md#camera-90-grid--25d-isometric-sprite-engine-d-009-d-020) won the comparison with live 3D (D-020).
- **Generated opening approved · 2026-12-30.** [Launch and confirmed restart](STATUS.md#starting-and-restarting) give you a Core and Bastion Wall in a [128×96 world](STATUS.md#generated-core-sites) with painted cliffs. The camera frames the clearing and both iron deposits. Flat belts can reach both deposits and coal. F3 controls the seed, starting area, grid and [factory balance](STATUS.md#factory-balance).
- **Approved in play.** The [quarry demo and HUD](visual-direction.md#opening-scene-review) passed visual review, with three fixes verified. The [cliff study](../design/assets/terrain-study/README.md) led to the approved taller ledge and [both belt loops](STATUS.md#ordered-roadmap).
- **Design direction.** See [scale progression](game-design.md#scale-progression), [wave rhythm](game-design.md#tower-defense-rhythm), [logistics ratios](game-design.md#logistics--ratio-math), [production depth](game-design.md#production-chain-depth--open-scope), [power](game-design.md#power-grid--energy-weapons-tradeoff), [combat roles](game-design.md#combat-roles--readability) and [research and victory](game-design.md#progression-unlocks--winloss-loop).

## Design references

The original milestone numbers describe scope. The [roadmap](roadmap.html) sets the provisional order.

### Seeded terrain

- **[Milestone 1.5 layout](procedural-terrain-research.md)** — Place Zones 1–3, the Core pad, Bastion chokepoint and winding river with guaranteed shallow fords before adding warped spot-noise ore patches.
- **[Custom terrain kit](procedural-terrain-research.md#61-exact-minimal-custom-asset-kit-100-agent-generated-zero-stock-packs)** — About 21 textures and atlases in the 2A + 2B style. Four seamless 512×512 ground textures cover alpine grass, quarry dirt, ochre scree and river gravel. The kit includes `river_caustics.png`, a 15-sprite red-ochre Dual-Grid `cliff_atlas.png` aligned 1:1 with `.Cliff` tiles, ore veins, two pine clusters, two boulders and three ground decals.
- **Rendering and checks** — The design calls for Vulkan splat blending and Poisson-disk prop placement in `app/`. [Terrain tests](../sim/settings_tests.blood) already search for flat routes across 100+ seeds. Use [ordinary play](visual-direction.md#generated-terrain-in-play) to judge the scenery.

### Combat and power

- **[Milestone 2.0 loop](phase-1-slice.md)** — Players choose **Send Next Wave** for waves 1–5. Projectile combat tests ammo supply and capacitor reserves. Scavenger Drones deposit salvage on a return belt. The Tech Assembler combines it with iron plates to make Tech Packs for the Core Lab. Clearing Wave 5 and completing Bridge research unlock the Zone 2 crossing.
- **Custom sprites** — Coal Boiler (+72 MW), Capacitor Bank (720 MJ, +36 MW), Ordnance Press, Tech Assembler, Twin Autocannon, Arc Discharge Pylon, Scavenger Drone Bay and drone, Skitter-Drone, Shielded Strider and Armored Breacher. Power values are preliminary.
- **Proposed QA** — Extend [the QA script](../scripts/qa_verify.sh) to cover live waves, power surges and brownout recovery.

## Documents

- **[STATUS.md](STATUS.md)** — Approved work, known limitations and QA checks.
- **[AGENTS.md](../AGENTS.md)** — Codex delegation and verification (D-025), build and Hyprland conventions, and the visual QA gate.
- **[visual-direction.md](visual-direction.md)** — Art direction, color/lighting rules, anti-clone differentiation, and references to concept art.
- **[game-design.md](game-design.md)** — Core gameplay pillars, scale progression, wave rhythm, logistics math, and open design questions.
- **[phase-1-slice.md](phase-1-slice.md)** — Exact vertical slice specification for our first playable pocket (built incrementally).
- **[decisions.md](decisions.md)** — Log of settled decisions, rationale, and explicitly rejected directions.
- **[long-term-vision.md](long-term-vision.md)** — Out-of-scope future ambitions (conquer-the-globe variable world sizes, multi-planet supply chains).
- **[simulation-research.md](simulation-research.md)** — Research on deterministic factory ticks, belt data structures, and TD balance simulation practices.
- **[procedural-terrain-research.md](procedural-terrain-research.md)** — Grounded engineering blueprint for realistic seeded procedural worlds, Vulkan splat-blended ground, 15-sprite Dual-Grid 1:1 cliffs, and custom modular terrain assets.
- **[tech-notes.md](tech-notes.md)** — Blood language notes and technical considerations (to be expanded once Blood is set up).

## Visual Assets & Interactive Mockups

- [Starter sprite kit](../design/assets/starter-kit-review.html) — Quarry miner, blast smelter, Core, wall, bridge and approved steel-apron conveyor.

- Concept Art: `design/concepts/`
  - Chosen visual north stars:
    - `design/concepts/02a-alpine-frontier-industrial.jpg` (World, heavy machinery, multi-level trestles)
    - `design/concepts/02b-canyon-ironworks-gorge.jpg` (Daylight clarity, figure-ground pop, river barrier)
- Interactive Visual Diagrams: `design/diagrams/`
  - `design/diagrams/frontier-expansion-loop.html` — Interactive 3-zone expansion map (`Phase 1 → 2 → 3`)
  - `design/diagrams/logistics-visual-compare.html` — Animated side-by-side comparison of 4 logistics styles with zoom toggle
  - `design/diagrams/ratios-and-chain-depth.html` — Belt tier upgrade path & chain depth comparison
  - `design/diagrams/combat-roles-showcase.html` — Animated 4-role turret vs. enemy readability showcase
  - `design/diagrams/playable-hud-mockup.html` — Interactive HUD & power/brownout state mockup
  - `design/diagrams/realistic-hud-overlay.html` — Minimal HUD composited over realistic 2.5D Alpine/Canyon artwork
  - `design/diagrams/progression-loops.html` — Research & unlock loop comparison (Two-Way Hybrid selected)
  - `design/diagrams/salvage-collection-compare.html` — Animated salvage collection comparison (Scavenger Drones selected)
  - `design/diagrams/phase1-ratio-sheet.html` — Interactive Phase 1 building roster, ratios & wave power balancer
  - `design/diagrams/phase1-map-and-waves.html` — Starter pocket blueprint & Wave 1–5 progression arc
- Native Blood Renders: `design/renders/`
  - `design/renders/milestone-0-live.png` — Early 2D software prototype (superseded by 3D `wgpu`)
  - `design/renders/assets-sheet.png` — Blender 5.3 studio showcase of all 12 agent-generated `.glb` models
  - `design/renders/compare-A2-live3d.png` — Contender A2: live Vulkan 3D with Hunyuan3D-2 Smelters
  - `design/renders/compare-B-25d-sprites.png` — **Winner (Contender B):** custom agent-generated 2.5D isometric sprites + FreeType HUD
  - `design/renders/milestone-1-live-25d.png` — **Milestone 1.0:** Live Vulkan 2.5D isometric sprite engine (`wgpu-native` + `SDL3` + FreeType HUD + Quarry Apron Belts)
- Automated Visual & Gameplay QA (`scripts/qa_verify.sh` → `design/qa/`):
  - [Ordinary play](../design/qa/sheet_play.png) — Starting views on seeds 0 and 19, a zoomed-out view and a miner on iron
  - `design/qa/sheet_world.png` — 4-view pan & zoom sweep (Quarry Demo, Central Core West, River East, Full Overview)
  - `design/qa/sheet_belts.png` — Multi-phase belt flow + backed-up item visibility verification
  - `design/qa/sheet_ux.png` — Real-input UX suite (build ghost, auto-turn L-drag & Auto-Bridge, invalid red ghost, Brownout HUD)
  - `design/qa/gameplay_clip.mp4` — 3-second real-time 60 TPS gameplay pan clip
