# Technical Notes (Blood)

> **Status:** **Full Blood toolchain installed & verified** (`blood 0.0.26`, `clang 23.1.5`, `lld`/`wasm-ld 23.1.5`, `wgpu-native v29.0.1.1`, Vulkan + Wayland/XCB/FreeType/HarfBuzz/Fontconfig). No game code written yet.

## Target Language & Installed Toolchain
- **Language:** [Blood](https://github.com/anomalyco/blood) `v0.0.26` (`#9278c48e`, store vintage `#33f2e756`).
- **Binary:** `~/.local/bin/blood` → `~/.blood/bin/blood` (on `PATH`).
- **Project Agent Skill:** [.agents/skills/blood/SKILL.md](../.agents/skills/blood/SKILL.md) (full `v0.0.26` bundle including `references/`, `examples/`, `std.sig`, and `pkg.sig`).
- **Host Environment (Arch/Omarchy Linux `x86_64`) — All Ready:**
  - **Window launch on Omarchy / Hyprland v0.57 (Lua):** After launching `./factorytower`, float, size (`1280×720`), and center its `class: factorytower` window via `hyprctl eval 'local w = "class:^factorytower$"; hl.dispatch(hl.dsp.window.float({ action = "set", window = w })); hl.dispatch(hl.dsp.window.resize({ exact = true, x = 1280, y = 720, window = w })); hl.dispatch(hl.dsp.window.center({ window = w }))'`.
  - `SDL3` `3.4.22` (native Wayland/X11 window + input + audio) & `Blender` `5.3.0` (headless `.glb` 3D asset generator)
  - `clang` `23.1.5` & `lld` / `wasm-ld` `23.1.5` (native + WebAssembly builds)
  - `wgpu-native` `v29.0.1.1` in `/usr/local/include/webgpu` & `/usr/local/lib/libwgpu_native.{so,a}` (native GPU `ui` windows)
  - Vulkan ICDs (`nvidia`, `intel`), `wayland-client` `1.26.0`, `xcb` `1.17.0`, `xkbcommon` `1.13.2`, `freetype2` `26.7.20`, `harfbuzz` `15.2.0`, `fontconfig` `2.18.4`.
- **Relevant First-Party Blood Packages (`blood pkg search`):**
  - `ui` / `ui.app` — GPU-rendered desktop windows (`v.canvas`, `v.image`, `v.rect`, `ui.Style`, springs/transitions)
  - `ui.web` (`[pure]`) — Browser / WebAssembly UI host
  - `gpu` (`[pure]`) + `shader` (`[pure]` WGSL fragment shaders that also run on CPU)
  - `image` (`[pure]`), `color` (`[pure]`), `math` (`[pure]` 2D/3D vectors, matrices, quaternions), `motion` (`[pure]` springs & easing), `noise` (`[pure]` seeded procedural noise), `audio` / `audio.sfx` (`[pure]` sound synthesis & effects)
  - `verify` (`[pure]`) + `blood test` (`--engine vm|native`, property testing, shrinking, replay tokens, deterministic service layers via `provide`)

## Native Blood Architecture (Settled — D-016, D-020)
We are building **100% Native Blood on Linux from Day 0** (no browser/WASM layer), split cleanly into cooperating modules developed side-by-side:
1. **`sim` (Pure Blood, zero UI/OS deps):** Deterministic 60 TPS fixed-tick factory, belt, power/capacitor, turret, drone, and wave simulation — verified continuously with `blood test` (`14/14` passing).
2. **`app` (Native GPU 2.5D Isometric Sprite Engine via `wgpu-native` v29 + `SDL3`):**
   - Direct Vulkan/`wgpu` hardware-accelerated 2.5D sprite renderer (floating & centered `1280×720` on Omarchy via `~/.config/hypr/hyprland.lua` rule `^factorytower$`).
   - Smooth 2D camera pan (`WASD`/Arrows/Middle-drag) and **cursor-centered zoom** (from Scale 1 close-up to Scale 3 megabase overview!).
   - Back-to-front isometric depth-sorted GPU sprite batching (`RGBA8UnormSrgb` mipmapped PNG sprite sheets/textures loaded via `libpng` + `libjpeg`) supporting:
     - Seamless custom `2A + 2B` terrain/cliff/river backdrop & modular tile sprites
     - Soft directional cast shadows, **additive molten-orange furnace & cyan energy glow sprites**, animated rising smoke & spark particles, and crisp translucent placement ghosts with Input/Output chevrons
     - Smooth continuous item interpolation along straight & curved corner Roller-Troughs
   - Crisp anti-aliased **FreeType** GPU HUD overlay (`GRID`, resource rates, compact build dock with real miniature sprite icons, on-demand hover Ratio Inspector).
   - Native `SDL3` audio stream playing synthesized industrial SFX (`place`, `remove`, `click`, ambient hum).
   - Headless offscreen `wgpu` PNG capture (`--screenshot`) for visual inspection & regression checks.
   - *(Future globe view — D-012: a lightweight 3D orbital world-map screen can sit above 2.5D playable sectors without changing the 2.5D sector renderer!)*

## Early Architecture Implications (From Design Decisions)
- **Deterministic fixed-tick simulation:** Because exact `items/min` ratios matter (D-004, D-014), the simulation core (miners, belts, machines, turrets, drones, wave spawns) should run on pure integer/fixed-point ticks completely decoupled from rendering — and can be tested headlessly in Blood's fast `blood test` VM/native runner with `verify.property`.
- **90° Logical Grid + 2.5D Projection (D-009):** All world logic lives on clean integer `(x, y, elevation)` grid coordinates (with auto-bridge tile resolution over river/chasm tiles), while the renderer projects that grid into a tilted 2.5D/isometric viewport.
- **Sector-Ready World Abstraction (Future-Proofing D-012):** Model a playable map as a self-contained `Sector` with clean boundary/export ports rather than assuming one global hardcoded plane — costs almost nothing in Phase 1, and leaves the door wide open later for stitching sectors onto selectable-size globes or linking conquered planets.
- **Data-driven & extensible content (D-006):** Items, recipes, machines, belt tiers, turret profiles, enemy archetypes, and frontier zones should be defined as clean data tables rather than hardcoded enums/branches — so scaling from a 2-hour Phase 1 slice to a 10h or 100h campaign is additive, never a rewrite.
- **Scale 1 → 3 performance:** Belt item movement and enemy pathing should be designed from day one with clean, cache-friendly data structures so scaling from 20 buildings to 1,000+ buildings stays rock-solid at 60 FPS.
- **Headless Balance & Economy Simulation (D-014, D-017):** High test coverage is a first-class requirement. Every milestone must ship with deterministic `blood test` suites covering exact `3,600`-tick ratios, conservation laws, brownout curves, deadlock freedom, and (for `app/`) projection round-trip + headless GPU screenshot verification. See [simulation-research.md](simulation-research.md).
