# FactoryTower — Design & Spec Docs

> Working specification for a Factorio + Tower Defense hybrid built in **Blood**, developed visually one step at a time.

## Current Progress

| Step | Topic | Status | Doc |
|---|---|---|---|
| 1 | Visual Direction & Original Identity | **Settled** | [visual-direction.md](visual-direction.md) |
| 2 | Scale Progression (`1 → 2 → 3`) | **Settled** | [game-design.md](game-design.md#scale-progression) |
| 3 | Tower Defense Rhythm & Expansion | **Settled** | [game-design.md](game-design.md#tower-defense-rhythm) |
| 4 | Logistics Flow & Ratio Math | **Settled** | [game-design.md](game-design.md#logistics--ratio-math) |
| 5 | Production Chain Depth & Power Grid | **Settled** | [game-design.md](game-design.md#production-chain-depth--open-scope) |
| 6 | Turrets, Enemies & Combat Readability | **Settled** | [game-design.md](game-design.md#combat-roles--power-vs-ammo-tradeoff) |
| 7 | Camera, 90° Grid, Auto-Bridges & HUD | **Settled** | [visual-direction.md](visual-direction.md#camera-90-grid--25d-projection) |
| 8 | Research, Unlocks & Win/Loss Loop | **Settled** | [game-design.md](game-design.md#progression-unlocks--winloss-loop) |
| 9 | Phase 1 Playable Slice Spec | **Settled** | [phase-1-slice.md](phase-1-slice.md) |
| 10 | Balance Simulation Research & Blood Setup | **Settled** | [simulation-research.md](simulation-research.md), [tech-notes.md](tech-notes.md) |
| 11 | Native Blood Architecture (`sim` + `app`) | **Settled (D-016)** | [tech-notes.md](tech-notes.md#native-blood-architecture-settled--d-016) |
| 12 | Milestone 0 · Deterministic `sim` Core | **Complete** | [phase-1-slice.md](phase-1-slice.md) |
| 13 | Visual Showdown · A2 (Live 3D) vs. B (2.5D Sprites) | **Settled → B (D-020)** | [visual-direction.md](visual-direction.md#camera-90-grid--25d-isometric-sprite-engine-d-009-d-020) |
| 14 | Milestone 1.0 · Live 2.5D Sprite Engine + Buttery Build Feel + Visual QA | **Complete** | [phase-1-slice.md](phase-1-slice.md) |
| 15 | Live opening quarry and HUD (D-024) | **Approved · Three fixes visually verified** | [Opening scene review](visual-direction.md#opening-scene-review) |
| 16 | Modular 2.5D terrain | **4×2 cliff study visually approved · One-tile cliff border and belt placement await in-game review** | [Ledge review](STATUS.md#ordered-roadmap) · [Cliff study](../design/assets/terrain-study/README.md) · [Terrain research](procedural-terrain-research.md) |

## Documents

- **[STATUS.md](STATUS.md)** — Current approval, known limitations, QA checks and next steps.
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
  - `design/qa/sheet_world.png` — 4-view pan & zoom sweep (Default, Central Core West, River East, Full Overview)
  - `design/qa/sheet_belts.png` — Multi-phase belt flow + backed-up item visibility verification
  - `design/qa/sheet_ux.png` — Real-input UX suite (build ghost, auto-turn L-drag & Auto-Bridge, invalid red ghost, Brownout HUD)
  - `design/qa/gameplay_clip.mp4` — 3-second real-time 60 TPS gameplay pan clip
