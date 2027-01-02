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
  - **Generated terrain (D-023)** must match the [approved quarry’s visual quality](docs/visual-direction.md#generated-terrain-in-play) from the first playable change onward. Judge the scenery in ordinary play across multiple seeds and zoom levels, both before and after building.
  - **No Flat Schematic Mockups for Visual Art:** Never ask the user to judge visual look/scale using flat SVG box diagrams — always show custom-rendered assets or real engine renders.

---

## 2. Working Style & Delegation Rules
- **Keep changes small** — Decide reversible details within scope. When practical, develop the art, UI and gameplay together in one small working change. Skip routine approvals of concepts, mockups and individual assets.
- **Explain consequential changes before implementation (D-027)** — For changes to player flow or game state, briefly tell the user what the player does and what happens, including what they start with, keep or lose. Proceed when the outcome is clear. If it’s genuinely ambiguous, ask one focused question with a recommendation. Resolve it before dependent work. Keep unrelated work moving.
- **[Reusable settings (D-029)](docs/decisions.md#d-029--reuse-settings-from-debugging-to-gameplay)** — Make every gameplay balance value tunable in F3 from the first implementation of a feature. This includes belt speed, miner and factory rates, and future ammo damage, weapon range and fire rate. The deterministic simulation owns typed settings, defaults, valid ranges and calculations shared by gameplay, the HUD and headless tests. Keep 60 TPS and 240 units per tile fixed. Reuse controls, validation and apply behavior in gameplay menus.
  - Keep one active game. Seed and starting area take effect only when the player confirms **Restart game**, replacing the current game. Cancel keeps the game and its progress. Grid visibility and balance changes apply immediately and survive restarts for the session.
- **[Logistics (D-030)](docs/decisions.md#d-030--read-the-line-by-watching-it)** — Players should see where work slows and why. Check simulated flow and visible motion separately.
- **[Exact rates and feedback (D-031)](docs/decisions.md#d-031--exact-rates-and-feedback)** — Drive gameplay, UI and effects from the same simulation events. Check exact timing, movement and counts under both steady and interrupted conditions.
- **Main agent (D-025)** — Coordinate with the user and delegate all execution, including coding, research, art, testing and documentation, to Codex `gpt-6.3-astra` subagents. Outside Captain mode, verify results directly, including personal visual and video inspection under D-022.
- **When T3 Captain is active** — The main agent only communicates, delegates via T3 `delegate_task` threads (provider `codex`, model `gpt-6.3-astra`) and verifies returned evidence. Never read files, run commands, browse, edit or inspect media yourself. Include scope, user preferences, relevant local skill names and expected evidence in each brief. Check the returned diff, commands, results and limitations against the request. Delegate missing checks or disputed findings. This applies wherever project docs assign verification to the main agent.
- **Subagents** — Complete assigned work yourself. Never delegate further. Return evidence and flag any additional work for the main agent to assign.
- **Availability** — If the required model or tool is unavailable, report it to the user. Do not substitute another model or tool.
- **Living Documentation:** Keep decisions and specs updated in `docs/` (`STATUS.md`, `README.md`, `decisions.md`, `visual-direction.md`, `game-design.md`, `phase-1-slice.md`, `procedural-terrain-research.md`, `simulation-research.md`, `tech-notes.md`).

### Superpowers in FactoryTower

- **Select by task** — Workers read and apply the relevant `.agents/skills/<skill>/SKILL.md` files, including those named in the brief. Resolve `superpowers:<skill>` locally. The dispatched-worker exemption in `using-superpowers` skips only that startup skill. Do not run every skill.
- **Design and plan** — Use `brainstorming` to resolve design choices and `writing-plans` to break down substantial multi-step work. Keep clear, small changes direct and follow D-027 for decisions without extra approval rounds.
- **Implement and verify** — Use `systematic-debugging` to find the cause of unexpected behavior before fixing it. Use `test-driven-development` for behavior changes, starting with a failing test. Use `verification-before-completion` to check claims against fresh results.
- **Review** — Use `requesting-code-review` to prepare review context when applicable and `receiving-code-review` to verify feedback before acting. The main agent dispatches reviews under D-026. Project rules override skill defaults for delegation, models, QA, review and delivery. Work directly on `main` by default, preserve pending work and commit only on approval. No pull requests.
- Keep Superpowers installation, settings and output inside this repository. Use the ignored `.superpowers/` at the repository root for scratch files and diagnostic reports. Clean up temporary directories when finished. If using the visual companion, set `SUPERPOWERS_DISABLE_TELEMETRY=1` and pass the repository root as `--project-dir`.

### Local review and approval on `main` (D-026)

- **Before editing** — Have a subagent capture a local baseline including staged, unstaged and untracked content. Leave pending work in place. Never stash or reset to isolate an iteration.
- **After required QA and before handoff** — For game logic, rendering, UI and interaction, integration or tooling, delegate one [Greptile CLI BASE review](docs/greptile-review.md) of the isolated iteration to a Codex `gpt-6.3-astra` subagent. Skip code review for routine docs, discussions and standalone art exploration. Still review art visually.
- **Separate independent review** — Only when explicitly requested or required by an applicable skill or project rule, the main agent starts a fresh read-only `$review-agent` via T3 `delegate_task`, provider `codex`, model `gpt-6.3-astra`, under the global independent reviewer rule. Have it check the full iteration against the starting baseline, including new files.
- **Before presenting** — The main agent verifies findings, delegates fixes, retesting and material follow-up reviews, and confirms the required visual and video checks under D-022. Report the actual review tier and any independent reviewing model. Disclose incomplete reviews and never substitute.
- **On user approval** — Automatically delegate a regular commit of exactly the approved work, whole or partial, and the push below without asking again. Keep the committed baseline working without unapproved dependencies. Ask only if scope or dependencies genuinely need the user's judgment. Reopen committed work for review only if it changes.
- **Before committing** — The delegate selects approved paths or hunks and preserves unrelated staged and unstaged work. Write the intended message afresh as plain text in the ignored `build/commit-message.txt`. Confirm FactoryTower is on `main` with no merge or other Git operation in progress and verify the entire staged diff contains exactly the approved selection. Run this command alone with no extra paths or flags, then verify the resulting commit and remaining changes.

  ```sh
  git -C /home/fbakkensen/repos/FactoryTower commit --file=build/commit-message.txt --
  ```

- **After verifying the commit** — Push only approved `main` history to `origin/main` with a normal fast-forward push (`git push origin main:main`). Verify that `git ls-remote origin refs/heads/main` reports the approved commit. Never force-push or open a pull request.

### Hands-on review in FactoryTower (D-027)

- **Verify mechanics headlessly** — The team checks placement, production, timing and routes in deterministic simulation tests, sweeping seeds for generated layouts. Keep diagnostic scenes for debugging. Never ask the user to certify a fixture or simulation timing.
- **Open the game before asking for approval** — After required QA, review and main agent verification (D-022, D-026), have a subagent open the tested interactive build on the user's desktop. Follow the launch and verification steps below for every playable change, even with passing tests, screenshots or video. Skip launch if the user opts out or the work is documentation only, discussion or otherwise unplayable.
- **Include the play check in the launch message** — Leave the game running. In the same message that tells the user where the game is open, the main agent must give a short check specific to this change. Use a few bullets covering where to look, what to do with which controls and what should visibly happen. Start from the player's current setup. Repeat the check when reopening the game.
- **One decision** — End that message with one focused question about the feedback or approval needed. Reopening continues the same review. The user can approve just part of the change.

### Living roadmap (D-028)

- Use the [visual roadmap](docs/roadmap.html) as the single source for changing priorities. Keep [status](docs/STATUS.md) factual. Roadmap proposals never override user decisions or authorize work.
- Show the milestones from the current build to the [first playable run](docs/roadmap.html#first-run), including the work to build the terrain. For each milestone, show what it depends on and what players can verify in game. Break the [next milestone](docs/roadmap.html#next) into concrete tasks, highlight one immediate in-game check and its expected result, and give later milestones progressively less detail.
- After every completed change and again at each full or partial approval, the main agent delegates roadmap reassessment and updates without waiting for a prompt. Weigh results and player feedback against the goal. Reorder, revise, defer or drop proposals as warranted. Record the review date, what changed and why.
- After each review, the main agent tells the user what changed or why the plan still stands, recommends one concrete next playable step, explains why it comes next and says how to judge it in game. The recommendation does not expand scope.
- At approval, mark only the accepted part complete. Include only the related roadmap edits in the same local D-026 commit as the approved work. Leave unapproved work pending.
- Roadmap maintenance needs no separate approval and does not trigger another reassessment. Skip edits that would only change a date.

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
- **Preserve progress** — Check for an existing game before each launch attempt. Reuse it if its running executable matches the tested build. If the build is stale or uncertain, explain and ask before replacing it. Never open a duplicate, kill or restart a session, or discard progress without permission.
- **Launch ordinary play** — Run `./factorytower` without flags or diagnostic fixtures. Ensure the game process survives the launch task ending. Let the rule above position the window. Keep desktop checks read-only. Never manipulate windows or run `hyprctl` window-matching/toggling scripts.
- **Verify after the launch task exits** — In Captain mode, have a separate T3 thread check the desktop afresh. Otherwise the main agent checks directly. For both new and reused sessions, confirm the tested process is alive and its exact-class `factorytower` window is mapped and visible. Match the window to the process ID and report its workspace.
- **If verification fails** — Investigate and retry safely, checking again for a running session first. If still blocked, tell the user what failed and keep playable approval pending.

### Mandatory Automated Visual, UX & Video QA Gate (D-022)
Before presenting ANY playable build or engine change to the user:
1. The assigned subagent runs `./scripts/qa_verify.sh` — this executes:
   - `blood check`
   - `blood lint` (must report **0 lint findings**)
   - `blood test` (all `sim/` + `app/` tests must pass)
   - `blood build --dev app.main -o factorytower`
   - `./factorytower --qa design/qa` (headless Vulkan pan/zoom void checks, 4-phase moving + backed-up belt pixel-diff item visibility checks, simulated real-input UI/UX journeys, and 90-frame live 60 TPS gameplay clip)
   - `ffmpeg` assembly of `sheet_play.png`, `sheet_world.png`, `sheet_belts.png`, `sheet_ux.png` and `gameplay_clip.mp4` in `design/qa/`.
2. Outside Captain mode, the main agent performs the following checks personally. In Captain mode, assign them to a **separate T3 verification thread** distinct from implementation. The verifier must open and inspect all four sheets and watch the full clip directly. Check ordinary play on `sheet_play.png` alongside the prebuilt quarry transport checks.
3. For terrain changes, the same verifier pans and zooms in ordinary play on multiple seeds before and after building. Compare lighting, detail, repetition and readability with the approved quarry. Screenshots, passing tests and the prebuilt demo alone cannot establish visual quality.
4. Report concrete observations from each sheet and the clip, any terrain seeds and zoom levels checked, and any limitations. Captain verifies this evidence before handoff. Do not present the build while any required check is incomplete.

---

## 4. Repository Map

| Path | Purpose |
|---|---|
| `workspace.blood` | Blood workspace manifest (`members: ["sim", "app"]`) |
| `sim/` | Pure deterministic 60 TPS simulation (`caps: []`), Base-12/60 rates, `TILE_UNITS = 240`, integer power math, tests (`world_tests.blood`) |
| `app/` | Native Vulkan 2.5D isometric sprite engine (`gpu25d.c/h`, `audio3d.c/h`, `engine.blood`, `main.blood`, `engine_tests.blood`) + `--qa` harness |
| `assets/sprites/` | Eight starter sprites (`core.png`, `smelter.png`, `miner.png`, `wall.png`, `bridge.png`, `belt_apron.png`, `belt_turn.png`, `splitter.png`), quarry ledge (`cliff.png`, `cliff_join.png`) and terrain backdrop (`terrain_zone1.jpg`) |
| `scripts/qa_verify.sh` | One-command check/lint/test/build/headless-QA/contact-sheet/MP4 gate |
| `docs/` | [Visual roadmap](docs/roadmap.html), design spec, decision log (`decisions.md`), current status (`STATUS.md`), and engineering research |
| `design/` | Approved concept art, raw custom asset sources, interactive design diagrams, renders, and QA contact sheets/video |
| `.agents/skills/blood/` | Installed Blood `v0.0.26` language & CLI skill reference |

---

## 5. Exact Where-We-Are & Next Up
See the [current build and QA](docs/STATUS.md) and [proposed next milestone](docs/roadmap.html#next).

The [opening quarry and HUD](docs/visual-direction.md#opening-scene-review) and the taller quarry ledge are approved. The ledge has a 4×2 belt-only top, a one-tile blocked rim and usable ground at the base. The user confirmed in game that [belt routing](docs/STATUS.md#ordered-roadmap) works around the irregular 12-tile loop at the lower left and the 8-tile loop on the summit.
