# AGENTS.md — FactoryTower Project Guide

> Lasting instructions, architecture rules, workflow conventions, and environment gotchas for any agent or contributor working on **FactoryTower**.

---

## 1. Project Identity & Core Vision
- **Game:** **FactoryTower** — a native Linux **Factorio + Tower Defense** hybrid combining steady-flow logistics, exact calculable Base-12/Base-60 ratios, and automation-driven scale progression (`Scale 1 → 2 → 3`) with telegraphed waves, tactical killboxes, power-vs-ammo tradeoffs, and a two-way research loop (ammo out → Scavenger Drones belt enemy salvage back to Core Lab).
- **Language & Stack:** Written in **Blood (`v0.0.26`)** with a pure deterministic simulation (`sim/`, `caps: []`) and a native Vulkan 2.5D Isometric Sprite Engine (`app/`, `wgpu-native v29` + `SDL3` + `FreeType` + `libpng`/`libjpeg` + procedural `SDL3` audio).
- **Visual Direction (D-001, D-020, D-021):** Grounded near-future heavy industrial blending **Concept 2A (Alpine Frontier)** and **Concept 2B (Canyon Ironworks)** — sunlit rocky alpine plateaus, terraced red-ochre cliffs, vivid turquoise river gorges, weathered cast-iron/ochre-yellow/slate-steel machinery, molten orange furnace glow, and clean cyan Core energy.
  - **Zero Factorio lookalikes:** Never copy Factorio yellow-chevron rubber belts, ribbed concrete walls, or rusty desert/biter aesthetics. Tier 1 belt is the approved **Outdoor Quarry Steel-Apron Conveyor**.
  - **100% Custom Assets Only:** NEVER download or import generic CC0/stock asset or texture packs (e.g., Poly Haven, AmbientCG). Every sprite, tile, and terrain piece must be custom-generated in our unified `2A + 2B` style.
  - **Asset creation** — Codex subagents use ChatGPT's built-in image generation for all new artwork and visual edits. They also prepare and export the sprites. Never use a separate image API.
  - **Consistency:** Use the approved smelter and the two-smelter scene as visual references. Compare new art beside the existing kit at gameplay zoom. Keep approved assets that fit and replace visible mismatches individually.
  - **No Flat Schematic Mockups for Visual Art:** Never ask the user to judge visual look/scale using flat SVG box diagrams — always show custom-rendered assets or real engine renders.

---

## 2. Working Style & Delegation Rules
- **Keep changes small** — Decide reversible details within scope. When practical, develop the art, UI and gameplay together in one small working change. Skip routine approvals of concepts, mockups and individual assets. Ask early only when the user's judgment could materially change direction or avoid costly rework.
- **Main agent (D-025)** — Stay available to coordinate with the user, guide progress and independently verify results. Delegate all execution, including coding, research, art, testing and documentation, to Codex `gpt-6.3-astra` subagents.
- **Subagents** — Complete assigned work yourself. Never delegate further.
- **Availability** — If the required model or tool is unavailable, report it to the user. Do not substitute another model or tool.
- **Living Documentation:** Keep decisions and specs updated in `docs/` (`STATUS.md`, `README.md`, `decisions.md`, `visual-direction.md`, `game-design.md`, `phase-1-slice.md`, `procedural-terrain-research.md`, `simulation-research.md`, `tech-notes.md`).

### Local review and approval on `main` (D-026)

- **Before editing** — Have a subagent capture a local baseline including staged, unstaged and untracked content. Leave pending work in place. Never stash or reset to isolate an iteration.
- **After tests and before handoff** — For game logic, rendering, UI and interaction, integration or tooling, the main agent starts a fresh, independent, read-only Codex `gpt-6.3-astra` `$review-agent` via T3 `delegate_task`. The reviewer reads applicable instructions and checks the complete iteration diff against that baseline, including new files. Exclude unrelated work and previously reviewed changes that remain unchanged. Skip code review for routine docs, discussions and standalone art exploration. Still review art visually.
- **Before presenting** — The main agent verifies findings, delegates fixes and retesting, requests fresh review as warranted and personally checks the required visuals and video (D-022). Name the reviewing model. If review fails, disclose it and never substitute.
- **On user approval** — Automatically delegate a regular local commit of exactly the approved work, whole or partial, without asking again. Keep the committed baseline working without unapproved dependencies. Ask only if scope or dependencies genuinely need the user's judgment. Reopen committed work for review only if it changes. No pushes or pull requests.
- **Before committing** — The delegate selects approved paths or hunks and preserves unrelated staged and unstaged work. Write the intended message afresh as plain text in the ignored `build/commit-message.txt`. Confirm FactoryTower is on `main` with no merge or other Git operation in progress and verify the entire staged diff contains exactly the approved selection. Run this command alone with no extra paths or flags, then verify the resulting commit and remaining changes.

  ```sh
  git -C /home/fbakkensen/repos/FactoryTower commit --file=build/commit-message.txt --
  ```

### Hands-on review in FactoryTower (D-027)

- **One decision** — After required QA, independent review and main agent verification (D-022, D-026), aim for one focused approval question about the tested result before expanding. The user can explicitly approve just part of it.
- **When playing helps** — If trying the change in game naturally helps that decision, have a subagent run the tested `./factorytower` on the user's desktop using the Hyprland rule below. Bring the change into view where possible, leave the game open and briefly explain where to look and which controls to use.
- **Other formats** — Use a still or clip when useful and say what remains unplayable. Never force a launch, rush integration or add an approval step just to show progress.

---

## 3. Hard Technical & Environment Rules

### Blood Language (`v0.0.26`)
- Always read [`.agents/skills/blood/SKILL.md`](.agents/skills/blood/SKILL.md) before writing or editing `.blood` code.
- **Syntax gotchas in Blood `0.0.26`:**
  - No `let mut` — local variables are mutable until borrowed.
  - No inherent `impl Type {}` — use companion methods `pub fn Type.method(arg: Type, ...)`; `impl` is for traits only.
  - Do not name parameters `self`.
  - Use `@overflow(wrap)` for intentional wrapping arithmetic (e.g., FNV hashes).
- **Clang 23.1.5 miscompile warning:** Always build dev binaries with `blood build --dev app.main -o factorytower` (avoid `-O2/-O3` until Clang/Blood resolves the loop-vectorization warning).

### Hyprland / Omarchy Desktop Window Launch (CRITICAL)
- The user runs **Omarchy Linux (Hyprland)** and wants `./factorytower` to ALWAYS open in **floating mode** (`1280×720`, centered).
- A permanent exact-class rule is already installed in `~/.config/hypr/hyprland.lua`:
  ```lua
  o.window("^factorytower$", { float = true, center = true, size = { 1280, 720 } })
  ```
- **Just run `./factorytower`** — Hyprland floats and centers it automatically from frame 0.
- **NEVER run `hyprctl` window-matching/toggling scripts** after launch (broad title matches previously caught the T3 Code window itself!).

### Mandatory Automated Visual, UX & Video QA Gate (D-022)
Before presenting ANY playable build or engine change to the user:
1. The assigned subagent runs `./scripts/qa_verify.sh` — this executes:
   - `blood check`
   - `blood lint` (must report **0 lint findings**)
   - `blood test` (all `sim/` + `app/` tests must pass)
   - `blood build --dev app.main -o factorytower`
   - `./factorytower --qa design/qa` (headless Vulkan pan/zoom void checks, 4-phase moving + backed-up belt pixel-diff item visibility checks, simulated real-input UI/UX journeys, and 90-frame live 60 TPS gameplay clip)
   - `ffmpeg` assembly of `design/qa/sheet_world.png`, `design/qa/sheet_belts.png`, `design/qa/sheet_ux.png`, and `design/qa/gameplay_clip.mp4`.
2. The main agent **visually inspects** the generated contact sheets (`sheet_world.png`, `sheet_belts.png`, `sheet_ux.png`) and watches `gameplay_clip.mp4` directly — never trust console `PASS` alone.

---

## 4. Repository Map

| Path | Purpose |
|---|---|
| `workspace.blood` | Blood workspace manifest (`members: ["sim", "app"]`) |
| `sim/` | Pure deterministic 60 TPS simulation (`caps: []`), Base-12/60 rates, `TILE_UNITS = 240`, integer power math, tests (`world_tests.blood`) |
| `app/` | Native Vulkan 2.5D isometric sprite engine (`gpu25d.c/h`, `audio3d.c/h`, `engine.blood`, `main.blood`, `engine_tests.blood`) + `--qa` harness |
| `assets/sprites/` | Eight starter sprites (`core.png`, `smelter.png`, `miner.png`, `wall.png`, `bridge.png`, `belt_apron.png`, `belt_turn.png`, `splitter.png`), quarry ledge (`cliff.png`, `cliff_join.png`) and terrain backdrop (`terrain_zone1.jpg`) |
| `scripts/qa_verify.sh` | One-command check/lint/test/build/headless-QA/contact-sheet/MP4 gate |
| `docs/` | Living design spec, decision log (`decisions.md`), current status (`STATUS.md`), and engineering research |
| `design/` | Approved concept art, raw custom asset sources, interactive design diagrams, renders, and QA contact sheets/video |
| `.agents/skills/blood/` | Installed Blood `v0.0.26` language & CLI skill reference |

---

## 5. Exact Where-We-Are & Next Up
The [opening quarry and HUD](docs/visual-direction.md#opening-scene-review) are approved. Visual QA confirmed the splitter, chimney smoke and build dock fixes. The [4×2 cliff study](design/assets/terrain-study/README.md) has visual approval only. In the earlier demo, the user placed belts at the base and confirmed the sides block placement. The [one-tile cliff border and belt placement](docs/STATUS.md#ordered-roadmap) await in-game review.
