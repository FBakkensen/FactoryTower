# Decision Log

A chronological record of design decisions, why we made them, and what we intentionally ruled out.

---

## D-001 · Gritty Grounded Industrial Style (No Factorio Asset Lookalikes)
- **Decided:** Grounded near-future heavy industrial blending Concept `2A` (Alpine Frontier machinery & multi-level trestles) with Concept `2B` (Canyon Gorge daylight clarity, figure-ground pop, and vivid river barriers).
- **Ruled out:**
  - Direct Factorio-style yellow-chevron rubber belts, ribbed grey concrete walls, and rusty desert + insectoid biters (too close to a raw copy; copyright & identity risk).
  - Pure geometric minimalism (`02`), cozy miniature diorama (`03`), and pixel art (`04`) — user prefers weighty industrial grit.
  - Overly extreme/flat takes: muddy Victorian dieselpunk (`1C`) and monochrome sterile lunar sci-fi (`1D`).

## D-002 · Automation-Driven Scale Progression (`1 → 2 → 3`)
- **Decided:** The game progresses across all three scales during a run — starting tight & tactical (`1`), growing into a sector fortress (`2`), and scaling into a frontier megabase (`3`) through automation.
- **Why:** Moving across scales via automation is one of the primary engines of Factorio's satisfaction and replayability.

## D-003 · Telegraphed Waves Inside Expandable Frontier Pockets
- **Decided:** Combine pure, telegraphed Tower Defense waves (Option 1) with player-paced expansion across natural terrain pockets (Option 3).
- **Ruled out:**
  - Option 2 (Living Frontier / escalating pollution-aggro strongholds) — too close to Factorio Deathworld and less distinct as a Tower Defense hybrid.
- **Why:** Delivers the best of Option 3 without its design/AI complexity, and lets our first playable slice focus cleanly on Phase 1.

## D-004 · Continuous Steady-Flow Belts with Exact Calculable Ratios
- **Decided:** Use continuous belt-style flow with deterministic `items/min` math (`60 / 120 / 240`), evolving visually in-place from Heavy Steel Roller-Troughs (`A`) to Mag-Track Pallet Rails (`B`).
- **Why:** Steady flow makes bottlenecks obvious at a glance and lets players calculate exact machine/resource/belt/turret ratios cleanly in mid- and late-game. Belt mechanics are kept; only Factorio's visual look is avoided.

## D-005 · Ramping Production Chain Depth (`Lean → Deep`)
- **Decided:** Start with lean 2–3 step chains in Phase 1 so the player enters real wave defense quickly, then ramp into deep multi-component industrial chains (shared intermediates, main bus, complex ordnance) in Phase 2–3+.
- **Why:** Gives fast early-game gratification without capping late-game engineering depth.

## D-006 · Open-Ended, Extensible Scope (`2h / 10h / 100h`)
- **Decided:** Do not artificially limit the game's long-term size during design. Build clean, data-driven foundations so a tight 2-hour playable slice works immediately while naturally supporting expansion into a 10-hour or 100-hour megabase game.
- **Why:** Scope should grow organically with excitement and playtesting rather than being boxed in upfront.

## D-007 · Foundational 4-Role Combat Quartet
- **Decided:** Start with four visually and mechanically distinct turret/enemy pairings (Twin Autocannon vs. Swarms, Arc Pylon vs. Shielded Striders, Siege Mortar vs. Armored Crawlers, Heavy Rail Lance vs. Wall-Breaker Bosses), designed as a data-driven base for future expansion.
- **Why:** Each turret creates a different factory supply puzzle and reads cleanly by silhouette & projectile color even at Scale 3 zoom.

## D-008 · Unified Power Grid & "Power as Ammo" Tradeoff
- **Decided:** Factory production uses power, and dedicated energy weapons (like the Arc Pylon) use **power directly as ammo** (zero belt logistics, high wave-time power spike risk).
- **Why:** Creates a razor-sharp strategic tradeoff between low-logistics energy weapons (fast to deploy, risk brownout spirals if capacitors/generation fall short) and belt-fed kinetic/ordnance weapons (more logistics work, completely immune to power brownouts once belted).

## D-009 · 90° Logical Grid + Automatic Bridges + Rich 2.5D Isometric Rendering
- **Decided:** Build simulation and placement on a crisp 90° orthogonal grid (with automatic steel truss bridging when dragging tracks over rivers/gaps), presented in a rich 2.5D tilted/isometric view.
- **Why:** Combines Factorio-fast alignment, ratio math, and blueprinting with the dramatic height, shadows, and tactile depth of Concepts `2A` and `2B`.

## D-010 · Ultra-Clean Default HUD with On-Demand Ratio Popups
- **Decided:** Default HUD shows only core vitals (Power/Capacitors, Wave status, compact bottom build dock); detailed ratio inspectors, resource strips, and zone overlays appear on demand via click or hover (exact feel to be tuned in prototype).
- **Why:** Preserves immersion and visual breathing room over the 2.5D world while keeping exact factory math one click/hover away.

## D-011 · Two-Way Hybrid Research Loop (Ammo Out, Salvage Back)
- **Decided:** Research combines crafted factory parts with enemy Salvage/Cores collected at the frontline and belted back into the Core Lab.
- **Why:** Ties the Tower Defense combat and Factory logistics into a single living two-way supply chain — waves aren't just a drain on ammo, they're also an input to progression.

## D-012 · Central Core Loss & Territory Conquest Win (Globe Vision Deferred)
- **Decided:** Losing the Central Core ends the run (walls/machines are recoverable). Winning means securing all frontier zones/breaches. Long-term vision of conquering selectable-size **globes** and linking conquered **planets** into an interplanetary supply chain is captured in [long-term-vision.md](long-term-vision.md) and kept out of scope for Phase 1.
- **Why:** Gives a thrilling north-star vision that naturally explains `2h / 10h / 100h` run lengths while keeping Phase 1 lean and achievable.

## D-013 · Scavenger Drone Bay for Frontline Salvage (From Phase 1)
- **Decided:** Frontline salvage collection uses a **Scavenger Drone Bay** launching tiny flying industrial drones that sweep wreckage across the killzone and deposit glowing Enemy Cores onto return Roller-Troughs.
- **Why:** Makes the battlefield feel alive immediately, gives generous collection coverage across killboxes, and naturally extends later to repair/construction drones.

## D-014 · Base-12 / Base-60 Highly-Composite Numbers & Future Balance Simulation
- **Decided:** Anchor all factory, belt, turret, and power numbers to **base-12 / base-60 highly composite values** (e.g., `60 / 120 / 240 items/min` belts, `12 / 24 / 30 / 60` item rates, and `6 / 12 / 24 / 36 / 72 MW` power steps) so ratios divide cleanly by `2, 3, 4, 6, 12` without ugly fractions.
- **Deferred next-stage research:** Before locking final balance numbers, research how Factorio/Mindustry/DSP structure headless economy & wave simulations and build a lightweight deterministic simulation harness (a great fit for Blood's fast tests).

## D-015 · Player-Triggered "Send Next Wave" Pacing
- **Decided:** Players can click to trigger the next wave on demand instead of being forced strictly by a countdown timer (with optional auto-wave/timer modes possible later as difficulty or QoL settings).
- **Why:** Respects the factory-engineering half of the game — you can take time to cleanly rewire ratios without unfair rush, or fire off waves rapidly the moment your line is ready.

## D-016 · Pure Native Blood from Day 0 (`sim/` + Native Desktop, No Web Layer)
- **Decided:** Drop browser/WebAssembly prototyping and build directly as a **100% native Blood Linux desktop application** from day 0, keeping the deterministic simulation (`sim`) cleanly separated from the native renderer/window layer (`app`) while developing both side-by-side.
- **Why:** Avoids throwaway browser scaffolding; aligns with our native desktop target and uses the already-installed `blood 0.0.26` + `clang 23` + `wgpu-native v29` toolchain directly.

## D-017 · High Automated Test Coverage & Deterministic Invariants
- **Decided:** Maintain high automated test coverage across both `sim/` (exact throughput ratios, strict item/energy conservation, brownout scaling, backpressure/deadlock freedom, placement rules, multi-minute determinism, property tests) and `app/` (projection round-trips, screen-to-tile picking, headless GPU render verification).
- **Why:** Factory + TD math breaks silently without invariants; Blood's incremental `blood test` makes thorough testing fast enough to run on every milestone.

## D-018 · Real-Time 3D Engine (`wgpu-native` + `SDL3`) & Agent-Generated `.glb` Assets
- **Decided:** Move directly to a **real-time 3D Vulkan/`wgpu-native` + `SDL3`** engine in Blood (PBR directional golden-hour sunlight, real-time soft shadow maps, animated turquoise river shader, native GPU HUD overlays, and native `SDL3` audio playback) loading standard **glTF 2.0 (`.glb`)** models authored via headless **Blender** Python scripts.
- **Why:** Avoids throwaway 2D sprite work, gives genuine `2A + 2B` material weight, lighting, and atmosphere from the start, puts audio right alongside visuals, and leads straight into the future **3D Globe** end goal.

## D-019 · Build Narrow — Prove One Visual "Beauty Corner" Before Scaling Wide
- **Decided:** Stop scaling out building/mechanic counts until **one narrow visual slice** (1 Hero Blast Smelter + short Roller-Trough + textured Alpine cliff, pine trees, and turquoise river) genuinely hits our approved `2A + 2B` visual bar with real PBR textures, normal maps, grime, and lighting.
- **Why:** Proves the art pipeline works on a single scene before investing across dozens of assets or gameplay systems.

## D-020 · Commit to Native GPU 2.5D Isometric Sprite Engine (Contender B Wins A/B Test)
- **Decided:** Commit to **Contender B** — a native Vulkan/`wgpu-native` + `SDL3` **2.5D Isometric Sprite Engine** (Factorio style) using 100% custom agent-generated, cleanly matted RGBA PNG sprites, seamless terrain/cliff/river artwork, soft dynamic cast shadows, additive molten/energy light spill, smoke/combat particles, crisp FreeType HUD, and `SDL3` audio — driven directly by our unchanged pure Blood `sim/`.
- **Why:** Side-by-side comparison (`compare-A2-live3d.png` vs `compare-B-25d-sprites.png`) showed Contender B hits true `2A + 2B` commercial-grade visual cohesion immediately across buildings, troughs, cliffs, pines, and water, generates new custom assets ~10× faster (~20–30s vs ~3.5m), and scales effortlessly to Scale 3 megabases (tens of thousands of GPU quads at 120+ FPS). Long-term **Conquer the Globe** fits cleanly as a 3D orbital sector-selection globe linking crisp 2.5D playable sectors.
- **Zero Stock Assets Rule:** All sprites and terrain art are 100% custom agent-generated in our unified `2A + 2B` style (no downloaded stock packs).

## D-021 · Approved Starter 2.5D Sprite Kit (Outdoor Quarry Apron Belt)
- **Decided:** Approved custom sprites for **Central Core**, **Blast Smelter**, **Bastion Wall**, **Steel Bridge**, and **Belt A · Quarry Steel-Apron Conveyor** (rejected indoor chrome warehouse rollers; saved **Belt B · Drag-Chain Trough** for potential alternate tier).
- Approval of the **Quarry Miner**, **90° Belt Turn** and **Dual Splitter** completes the [eight-sprite starter kit](../design/assets/starter-kit-review.html).
- The [deep drill](../design/assets/hero-drill-concept.jpg) was a stand-in for Milestone 1.0. The live opening now uses a [surface quarry crusher](../design/assets/quarry-crusher.md).

## D-022 · Permanent Automated Visual, UI/UX & Gameplay Video QA Gate
- **Decided:** Build a permanent, one-command headless Vulkan QA gate (`./factorytower --qa <dir>` + `scripts/qa_verify.sh`) that runs `blood check`, `blood lint`, `blood test`, renders world pan/zoom sweeps, multi-phase + backed-up belt item visibility checks, simulated real-input UI/UX journeys, and a 3-second real-time `gameplay_clip.mp4` video — plus 3 tiled contact sheets (`sheet_world.png`, `sheet_belts.png`, `sheet_ux.png`) that the agent visually inspects before presenting any build.
- **Why:** Single default-camera screenshots missed both the west terrain backdrop cutoff around the Core and the painter's-order belt occlusion bug when items moved or backed up. Self-verifying visuals + video catches rendering, layout, and UX regressions automatically on every milestone.

## D-023 · Seeded Procedural Worlds & Modular 2.5D Terrain Assets
- **Decided:** Replace the single `terrain_zone1.jpg` backdrop with true **seeded procedural worlds** in `sim/` (Macro Geography First, Noise Second + BFS playability validator) rendered via **modular custom 2.5D terrain assets** in `app/` (4 seamless ground textures with Vulkan splat-blending + macro-noise tinting, dual-scrolling turquoise river caustics, 15-sprite Dual-Grid modular cliff atlas aligned 1:1 to `.Cliff` tiles, and Poisson-disk scattered pines/boulders/scree).
- **Why:** Enables replayable seeds, exact 1:1 cliff/river collision matching, expandable Zone 1 → 2 → 3 pockets, and variable map/globe scales while preserving our painted `2A + 2B` visual fidelity. Research blueprint captured in [procedural-terrain-research.md](procedural-terrain-research.md).

## D-024 · Develop the interface and game together

Review one small playable scene at a time. The user approved the [live opening quarry](visual-direction.md#opening-scene-review) for its visual direction, scale, belt art and HUD styling. Visual QA confirmed the fixes to splitter orientation, chimney smoke alignment and build dock clearance.

The user approved the [4×2 cliff study](../design/assets/terrain-study/README.md) and the taller playable ledge with its belt-only top, one-tile blocked rim and usable ground at the base. The user also approved [belt routing around both loops](STATUS.md#ordered-roadmap) in play.

## D-025 · Delegate execution to Codex subagents

The main agent stays available to coordinate with the user, guide progress and verify results directly. It delegates all execution, including coding, research, art, testing and documentation, to Codex `gpt-6.3-astra` subagents. Each subagent does its own work without further delegation. Report any unavailable model or required tool to the user and never substitute another.

Art subagents use ChatGPT's built-in image generation for new artwork and visual edits, then prepare and export sprites themselves. Never use a separate image API. Keep original sources with the runtime exports. The [quarry miner](../design/assets/quarry-crusher.md) shows how to match the reference machine's perspective, lighting and materials.

## D-026 · Review locally and commit each approval

We iterate directly on `main`. After tests and before presenting technical changes, a fresh read-only Codex `gpt-6.3-astra` `$review-agent` reviews the iteration against its starting state. This keeps earlier pending work out of the review. The main agent verifies findings and personally checks required visual QA.

Each user approval authorizes a delegate to commit exactly the approved portion locally without asking again. The rest stays pending. Review only subsequent changes to approved work.

At startup, Codex loads the [commit rule](../.codex/rules/factorytower.rules) when it trusts this project's `.codex` layer. Stricter policies still apply. The rule matches a command prefix. The final `--` ends option parsing, but Git still accepts paths after it. The [delegate](../AGENTS.md#local-review-and-approval-on-main-d-026) must check the branch, approval and full index and append nothing. The rule grants no additional permission to stage, push, reset, amend, merge, bypass hooks or work in another repository.

## D-027 · Review one small working change at a time

Decide reversible details within scope and iterate on art, UI and gameplay together where practical. Routine approvals of concepts, mockups and individual assets can lead to repeated decisions once the pieces interact. Ask early only when the user's judgment could materially change direction or avoid costly rework.

After the checks in D-022 and D-026, aim for one focused decision on the tested result before expanding. The user can explicitly approve a subset. Use [hands-on review](../AGENTS.md#hands-on-review-in-factorytower-d-027) when trying the change helps that decision. A still or clip may be enough. Never force a launch, rush integration or add an approval stage for a demonstration.

## D-028 · Reassess the roadmap after every change

The [visual roadmap](roadmap.html) is the single source for changing priorities. A playtest can change which question is worth answering next. The [status page](STATUS.md) records what works today. Standing user decisions still apply.

Show how the current build reaches the [first playable run](roadmap.html#first-run), including how the terrain gets built. Each milestone names its prerequisites and an outcome players can verify. Detail the tasks for the [next milestone](roadmap.html#next) and highlight one immediate in-game check with its expected result. Use progressively less detail further out.

After every completed change and again at each full or partial approval, the main agent [delegates reassessment and updates](../AGENTS.md#living-roadmap-d-028) without waiting for a prompt. Weigh results and player feedback against the goal. Revise, reorder, defer or drop proposals when warranted. Record the review date, what changed and why. Skip date-only edits.

Each time, the main agent tells the user what changed or why the plan still stands, recommends one concrete next playable step and explains why it comes next and how to judge it in game. This adds no approval step and does not expand scope. Mark only accepted work complete and include its roadmap update in the same local commit under D-026. Leave pending work uncommitted. Roadmap maintenance does not trigger another review.
