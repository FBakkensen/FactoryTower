# Procedural Terrain Research & Engineering Blueprint

> **Goal:** Replace the single static `terrain_zone1.jpg` backdrop with true, deterministic, seed-driven **Alpine-Canyon (`2A + 2B`)** worlds in FactoryTower (`wgpu-native` + `SDL3` + pure Blood `sim/`) — matching or beating `terrain_zone1.jpg`'s painterly daylight quality while staying **100% strategically playable**, **exact 1:1 on our 90° grid**, and **100% custom agent-generated art** (zero stock packs).
>
> **Original research context.** This blueprint used `sim/types.blood` (`MAP_W = 48`, `MAP_H = 32`, `TileKind`, `elevation: u8`), `sim/world.blood` (`build_zone1_terrain`), `app/engine.blood` (`HALF_W = 56.0`, `HALF_H = 30.0`, slope `30/56 = 0.5357`), and `app/gpu25d.c` (`WGSL_QUAD`, Vulkan `wgpu-native v29.0.1.1`, mipmapped `RGBA8UnormSrgb` textures, `repeat_mip_sampler`).
>
> **Current build.** [Ordinary play and the Core diagnostic](STATUS.md#generated-core-sites) now use a [128×96 generator](../sim/terrain.blood) with variable 3×3 starter deposits. The demo and river diagnostics retain the 48×32 layout used in the examples below.

---

## Executive Summary

| Problem | Naive Approach (Avoid) | Recommended FactoryTower Solution |
| --- | --- | --- |
| **Unplayable blobby maps** | Threshold pure Perlin/Simplex heightmap | **Macro Geography First, Noise Second:** deterministic sector skeleton (`Zone 1 → 2 → 3`, Core pad, Bastion choke, river + fords) warped by **domain-warped fBm** and **ridged multifractal** detail |
| **Fake straight rivers / blocked lanes** | Sine-wave column (`x = 33 ± 1`) | **Perturbed Catmull-Rom / gradient-descent river gorge** with variable width, gravel bars, animated turquoise flow shader, and **guaranteed 4–6 tile Fords** + BFS reachability check |
| **Blobby or unfair ore placement** | Independent random tile scatter or rigid 3×3 squares | **Spot-noise cones + warped Voronoi clusters** placed on guaranteed zone anchors (Iron/Coal starter → Copper/Crystal across river → rich outer pockets) with Core clearance |
| **Visible ground tiling grid** | Repeat one seamless 1×1 dirt/grass tile | **World-space splatmap shader** blending 3–4 seamless `2A + 2B` ground textures + **macro-noise tinting** + **2×2 / 4×4 patch decals** (Factorio approach) |
| **Flat or confusing cliffs** | Solid flat rock tile or full 47-tile blob set | **Dual-Grid 15/16-case modular cliff autotiler** offset by `(-0.5, -0.5)` with tall vertical skirts, shadow aprons & scree decals — exact **1:1 logical `.Cliff` collision** |
| **Sterile or cluttered props** | Uniform `rand()` tree placement | **Bridson's `O(N)` Poisson-Disk Sampling** (blue noise), auto-suppressed on pads/ores/fords/lanes and cleared on build |

---

## 1. Why Naive Procedural Terrain Looks Fake (and How Real Games Fix It)

Pure Perlin or Simplex heightmaps thresholded into `River / Ground / Cliff` almost always fail for a **Factory + Tower Defense** game for three reasons:

1. **Geological soup:** Low-frequency noise creates rounded, undifferentiated blobs instead of flat buildable plateaus cut by sharp canyon terraces and drainage channels.
2. **Broken gameplay topology:** Random noise regularly spawns unplayable seeds — a cliff pinching shut the enemy lane, a river isolating the starter Iron patch, or the Core cramped against a jagged wall with zero bus room.
3. **Unreadable symmetry:** Without deliberate macro landmarks, every zone looks identical at Scale 3 zoom and the player loses the instant spatial read of *"safe factory floor vs. chokepoint vs. frontline across the turquoise river."*

### How Shipped Strategy & Factory Games Solve This

| Game | Terrain Strategy | Strategic Guarantee |
| --- | --- | --- |
| **Factorio 2.0 (FFF #390, #401)** | Composable noise expressions: **basis/fractal noise** for landmasses, **ridge-based elevation** for plateaus/canyons (replacing pre-2.0 concentric rings), and **spot noise** for ore cones. | Starting area mask suppresses cliffs and guarantees starter Iron/Coal/Copper/Stone/Water near spawn. |
| **They Are Billions** | Template-constrained patch generator stamping impassable forests, rock ridges, and lakes around a central Command Center. | Balanced ring of wood/stone/iron nodes and defensible chokepoints surrounding the opening pad. |
| **Mindustry** | Sector maps combine directional terrain masks (canyon walls, spawn craters, fluid channels) with layered noise ore blobs. | Enemy spawn points always retain open pathing lanes to the Core; ore tiers match sector progression. |
| **RimWorld** | Macro world-tile parameters (biome, hilliness, river size, coastline) steer local elevation/feature passes. | Rivers carve continuous crossing channels; soil fertility and mineral veins follow rock strata. |
| **FactoryTower (Recommended)** | **Macro Geography Skeleton + Noise Detail** inside a `48×32` (scalable to `96×64+`) `Sector`. | **Zero unplayable seeds:** deterministic `verify.property` invariants guarantee Core pad, Bastion choke, ford crossings, and all escalating ore pockets. |

### The "Macro Geography First, Noise Second" Pipeline

Never ask noise *"should there be a canyon here?"* Instead, **design the strategic graph first**, convert it to a signed distance field (SDF) / mask grid, and let noise **only sculpt natural silhouettes**:

```mermaid
flowchart LR
    S["1. Seed (u64)<br/>PCG / SplitMix64"] --> M["2. Macro Skeleton<br/>Core pad, Bastion choke,<br/>Zone 1/2/3 anchors, Breach gates"]
    M --> E["3. Elevation Field<br/>Plateau SDF + Ridged Multifractal<br/>cliff rims (Musgrave)"]
    E --> R["4. River Gorge Carve<br/>Perturbed spline / gradient path<br/>+ variable width + Ford flattener"]
    R --> O["5. Mineral Patches<br/>Spot-noise cones + warped clusters<br/>with Core/choke exclusion"]
    O --> B["6. Biome & Splat Weights<br/>Moisture (dist to river) + slope +<br/>domain-warped fBm"]
    B --> V["7. Playability Validator<br/>BFS connectivity, choke width,<br/>Core pad & ore count invariants"]
    V --> P["8. Visual Pass (app/)<br/>Dual-Grid cliffs, splat shader,<br/>Poisson-disk props & decals"]
```

#### Key Noise Primitives (Cheap & Deterministic)

- **Domain-Warped fBm (Inigo Quilez):** Feeds low-frequency fBm back into the sampling coordinates before evaluating the final terrain/biome field:
  ```text
  q = ( fbm(p + (0.0, 0.0)), fbm(p + (5.2, 1.3)) )
  f = fbm(p + k * q)    // k = 2.0..4.0 tiles gives crisp rocky meanders, never blobby circles
  ```
- **Ridged Multifractal (F. Kenton Musgrave):** Inverts folded noise (`signal = 1.0 - abs(noise(p))`, optionally squared) with multifractal feedback weighting between octaves. Produces sharp **canyon rims and Alpine fault ridges** instead of puffy hills — ideal for carving terraced ochre cliffs around the perimeter of plateaus.
- **Keep Core & Bus Flat:** Multiply all elevation/ridge noise by a smooth `macro_mask(x, y)` that is `0.0` inside the Core buildable plateau and Bastion corridor and ramps to `1.0` near map margins and Zone boundaries.

---

## 2. Realistic Rivers, Canyons, Fords & Resource Placement

FactoryTower's current `sim/world.blood` uses a hardcoded `river_center = 33 ± 1` column and rigid `3×3` square ore blocks. Here is how to upgrade both to look organic and geologically believable while staying strictly deterministic on the `90°` grid.

### 2.1 Winding Turquoise River Gorges & Guaranteed Fords

1. **Macro Anchors:** Pick 4–6 river control points running roughly north-to-south (or diagonally across the sector frontier boundary), constrained to stay east of the Zone 1 Bastion choke (e.g., `x ∈ [30, 36]` on a `48×32` map) and inside safe margin bounds.
   - *Alternative for larger multi-zone sectors:* Use **Amit Patel's Red Blob Games downhill flow** — assign a gentle macro slope across the sector, add ridges, pick a high-elevation rim source, and trace steepest descent (with small random tie-breaking / A* cost weighted by elevation + noise) to carve a continuous channel that respects canyon walls naturally.
2. **Organic Meander:** Evaluate a **Catmull-Rom spline** through the control points and apply low-frequency 1D domain-warped perpendicular displacement (`±2.5` tiles) so the gorge sweeps naturally instead of zig-zagging.
3. **Variable Channel Width & Layered Banks:** For every grid cell `(x, y)`, compute `d = distance_to_river_centerline(x, y)` and perturb by small fBm (`±0.45` tiles). Classify into distinct visual & logical bands:
   - `d ≤ half_w * 0.55` → **Deep Turquoise Channel** (`TileKind.River`, `elevation = 0`, deep teal-blue)
   - `half_w * 0.55 < d ≤ half_w` → **Shallow Turquoise Rapids** (`TileKind.River`, `elevation = 0`, brighter cyan + white foam streaks)
   - `half_w < d ≤ half_w + 1.35` → **Wet Cobble / Gravel Bar** (`TileKind.Ground`, darkened splat weight + pebble decals, **buildable for bridge abutments!**)
   - `half_w + 1.35 < d ≤ half_w + 2.6` → **Riverbank Lip / Riparian Grass** (lush Alpine grass splat, driftwood & boulder props)
4. **Guaranteed Shallow Fords (Enemy Lanes + Early Crossings):**
   - Explicitly pick 1–2 ford locations along the spline (e.g., main central breach lane, optionally a secondary flanking crossing in Zone 2+).
   - Flatten a **4–6 tile tall** crossing band (matching current `y ∈ [13..18]` intent) to `TileKind.Ford`, `elevation = 1`, widen the gravel-bar splat slightly across both approaches, and suppress deep-water foam and tall bank boulders inside the lane so **readability is instant at Scale 3 zoom**.
   - Auto-bridge rule (`World.can_place(.RollerTrough)`) remains identical: dragging a steel Roller-Trough across any `.River` tile seamlessly places `is_bridge = true` Truss Bridge sprites.

### 2.2 Escalating, Geologically Clustered Mineral Patches

Following **Factorio FFF #390's Spot Noise** and **warped metaball/Voronoi** principles:

1. **Zone-Locked Placement Anchors (Guarantees Fair Progression):**
   - **Zone 1 Safe Pocket (West of Bastion Choke):**
     - `IronOre` ×2 patches (one close NW for starter line, one slightly larger mid-south for expansion)
     - `CoalOre` ×1 patch (SW, clear of Core bus)
     - **Strict exclusion:** Core pad (`radius ≥ 4` tiles around Core `3×3`), main horizontal bus corridor, Bastion choke opening.
   - **Zone 2 Across the Turquoise River (East of River):**
     - `CopperOre` ×1–2 richer patches (forces building a bridge or pushing across the Ford!)
     - `CrystalOre` ×1 rich patch (rewards securing Zone 2)
   - **Future Zone 3 Outer Frontier:** Richer multi-node veins scaled by distance-from-Core multiplier.
2. **Realistic Non-Square Cluster Shape (Spot Noise + Warped Disk):**
   - Instead of `x ∈ [9..11] && y ∈ [8..10]`, compute a richness cone around patch center `(cx, cy)`:
     ```text
     p_w = (x, y) + warp_strength * fbm2(x * 0.25, y * 0.25)
     richness = max(0.0, 1.0 - dist(p_w, (cx, cy)) / radius)
     ```
   - Keep every cell where `richness > threshold` (typically `0.22–0.32`), producing **irregular 8–18 tile organic kidney/vein shapes** that never look stamped with a cookie cutter.
   - Run **one light cellular-automata cleanup pass**: remove isolated 1-tile stray ore specks (unless adjacent to ≥2 ore tiles) and fill 1-tile interior holes so players can cleanly tile `2×2` Miners across a patch.
   - Store a deterministic `ore_density: u8` (`1..3` visual richness tier, optional) so outer rim tiles render sparse flecks while core tiles render dense metallic seams!
3. **Mandatory Playability Validator (Run Inside `sim/` + `blood test`):**
   - Core `3×3` pad and `r = 3` surrounding halo contain **0 cliffs, 0 rivers, 0 ores**.
   - Every Zone 1 starter patch meets minimum contiguous tile count (e.g., `Iron ≥ 9`, `Coal ≥ 7`).
   - **BFS flood fill** from Core center reaches every Zone 1 ore patch **without crossing `.River` or `.Cliff`**.
   - **BFS flood fill** from every East-edge enemy breach spawn reaches the Core through a `.Ford` and Bastion choke of width `≥ 3` walkable tiles.
   - On failure (should be `< 1%` with macro skeletons), deterministically bump `seed_attempt += 1` (up to e.g. 16 retries) so **every seed is guaranteed fun**.

---

## 3. Eliminating Grid Repetition on 2.5D Ground (The "No-Tiling" Secret)

The #1 giveaway of amateur 2D/2.5D procedural terrain is visible repeating squares — even with "seamless" textures, the human eye locks onto any dark smudge or pebble cluster repeating every 112 px.

### 3.1 What Factorio Actually Does (FFF #199, #214)

- **Multi-Tile Ground Variations:** Instead of repeating `1×1` tiles, Factorio maintains **`1×1`, `2×2`, and `4×4`** tile patches (~16 variants per size for key ground types) so large color sweeps and rock strata span multiple logical tiles without repeating.
- **Runtime Transition Masks:** Tile edges are never hard-baked onto square tiles. Instead, a priority-ordered overlay pass stamps **soft alpha-masked border sprites** where grass meets dirt, dirt meets wet sand, or plateau meets canyon floor.
- **Two-Layer Material + Detail Architecture (FFF #214):** Separates a **low-frequency world-space albedo/material variation layer** from a **crisp high-frequency detail layer** (gravel grain, cracks, concrete seams), eliminating visible grid alignment under oblique 2.5D projection.
- **Independent Decorative Pass:** Hundreds of tiny low-contrast decals (pebbles, dry grass tufts, rock cracks, soil stains, scree) sit above the ground blend to fool the eye into reading a continuous painted vista.

### 3.2 Dual-Grid & Wang Tiles for Smooth Terrain Transitions

Popularized by **Oskar Stålberg** (*Townscaper*) and mathematically generalized by **BorisTheBrave**:

- Traditional 8-neighbor blob autotiling requires **47 unique tiles** (or 256 without symmetry folding) and struggles to render nicely rounded corners.
- A **Dual-Grid** shifts the visual rendering grid by **half a cell (`-0.5, -0.5`)**. Each visual corner-tile sits over the intersection of 4 logical cells `(tx, ty)`, `(tx+1, ty)`, `(tx, ty+1)`, `(tx+1, ty+1)` — giving a **4-bit Marching Squares lookup (`2⁴ = 16` cases; 14–15 non-empty, or just 6 base shapes if rotated/mirrored)** with smooth organic curves and **zero edge-aliasing artifacts**.
- **For ground biome blending in FactoryTower, we can do even better than sprite transitions** — because we already have a **real Vulkan `wgpu-native` fragment shader!**

### 3.3 Recommended Approach for FactoryTower's `wgpu-native` Vulkan Shader

Instead of generating dozens of grass-to-dirt transition PNGs, render the ground plateau as **one single world-aligned textured mesh/quad** (only 2 triangles — practically free on GPU!) sampled by a dedicated `terrain_splat` WGSL pipeline:

1. **Splatmap Texture (`48×32` or upsampled `192×128` bilinear `RGBA8Unorm`):** Uploaded once per sector seed.
   - `R` = Alpine Frontier grass / moss plateau (`2A`)
   - `G` = Packed rocky quarry dirt / dusty buildable pad (`2A + 2B`)
   - `B` = Red-ochre canyon scree / cliff-base dust (`2B`)
   - `A` = Wet dark gravel / riverbank cobble
2. **4 Seamless Tileable Detail Textures (`512×512` `RGBA8UnormSrgb`, mipmapped, `repeat_mip_sampler`):** All custom agent-generated in `2A + 2B` daylight style. Sampled in **world coordinates** (projected onto our isometric ground plane so textures foreshorten naturally with `HALF_W = 56, HALF_H = 30`!).
3. **Zero-Cost Macro-Variation & Detiling (Eliminates Scale 3 Repetition!):**
   - Sample a **low-frequency procedural value/fBm noise** (or tiny `256×256` seamless grayscale noise texture) at `0.06×` world frequency to modulate **brightness (`±12%`) and warm/cool hue shift** (sun-baked ochre vs. cool alpine shadow patch).
   - **Optional Phase 2 Upgrade — Hex/Stochastic Texture Bombing (Inigo Quilez):** Blend 2–3 hashed UV-offset taps per layer using smooth weights based on distance to cell centers. Completely breaks up visible tiling even on uniform desert or grass flats at max zoom-out!
4. **Height-Blended Seams (Huge Quality Boost):** Rather than soft linear mud-blending between dirt and cobble, bias the splat weights by each texture's luminance (or optional height alpha channel) so **pebbles poke cleanly through dirt** instead of turning into blurry mush.
5. **Multi-Tile Patch Decals Above the Splat Layer:** Stamp sparse `2×2` and `4×4` custom RGBA overlay decals (eroded strata cracks, mossy boulder rings, dry scrub, scree fans) directly over the splat surface to match `terrain_zone1.jpg`'s painterly variety.

#### Sketch WGSL Splat Fragment Shader (Matches Existing `FrameUniforms` Linear-sRGB Setup)

```wgsl
@fragment fn fs_terrain(in: VSOut) -> @location(0) vec4<f32> {
    // 1. Sample smooth terrain splat weights (bilinear, clamped to sector bounds)
    let w_raw = textureSample(splat_tex, clamp_samp, in.grid_uv);
    // 2. Warp tile-scale UVs slightly with low-freq noise for organic seams
    let macro_n = textureSample(macro_noise_tex, repeat_samp, in.world_uv * 0.08).r;
    let detail_uv = in.world_uv * 0.25; // 1 seamless 512px texture spans 4x4 logical tiles

    // 3. Height-biased weight sharpening (prevents muddy linear crossfades)
    let c_grass  = textureSample(tex_grass,  repeat_samp, detail_uv);
    let c_dirt   = textureSample(tex_dirt,   repeat_samp, detail_uv * 1.07 + vec2<f32>(0.31, 0.17));
    let c_ochre  = textureSample(tex_ochre,  repeat_samp, detail_uv * 0.93 + vec2<f32>(0.62, 0.44));
    let c_gravel = textureSample(tex_gravel, repeat_samp, detail_uv * 1.25 + vec2<f32>(0.13, 0.79));

    let h = vec4<f32>(c_grass.a, c_dirt.a, c_ochre.a, c_gravel.a);
    let blended_w = max(w_raw * (0.65 + 0.7 * h) - vec4<f32>(0.15), vec4<f32>(0.0));
    let w = blended_w / max(dot(blended_w, vec4<f32>(1.0)), 0.0001);

    var rgb = c_grass.rgb * w.r + c_dirt.rgb * w.g + c_ochre.rgb * w.b + c_gravel.rgb * w.a;

    // 4. Low-frequency macro tinting breaks up ALL grid repetition at Scale 3 zoom
    let macro_tint = mix(vec3<f32>(0.88, 0.91, 0.95), vec3<f32>(1.10, 1.05, 0.96), macro_n);
    rgb *= macro_tint;

    if (u.encode_srgb > 0.5) {
        rgb = pow(clamp(rgb, vec3<f32>(0.0), vec3<f32>(1.0)), vec3<f32>(1.0 / 2.2));
    }
    return vec4<f32>(rgb, 1.0);
}
```

> **Bonus — Animated Turquoise River Shader:** In the same pass (or a separate `river` mask pass), evaluate `w_river` from a `river_mask` texture (`R` = water depth, `G` = flow dir X, `B` = flow dir Y). Scroll two dual-phase normal/caustic foam textures along `(flow_x, flow_y) * u.time_sec`, blend deep teal (`2B`) → vivid turquoise shallows → animated white foam along bank lips & Ford rock edges. Because `FrameUniforms.time_sec` already exists in `app/gpu25d.c`, animated water requires **zero extra per-frame CPU work!**

---

## 4. Realistic 2.5D Isometric Cliffs & Elevation (1:1 Grid Collision)

Cliffs are the visual hero of **Alpine Frontier (`2A`) + Canyon Ironworks (`2B`)**. The key trick used by **Factorio** (FFF #219, #401), **Age of Empires II**, and **They Are Billions** is decoupling **visual cliff silhouette** from **exact 1:1 tile collision**:

- **Logical Layer (`sim/`):** Simple integer `Cell.terrain == .Cliff` and `Cell.elevation: u8` (`0` = river bed, `1` = buildable plateau, `2` = high cliff mesa; easily extended to `3` later for dramatic terraced canyon rims). Every collision and placement check stays an exact `O(1)` cell lookup.
- **Visual Layer (`app/`):** Uses **Dual-Grid 16-case Marching Squares** offset by `(-0.5, -0.5)` from logical cells!

### 4.1 Why Dual-Grid Wins Over Standard 47-Tile Blob Cliffs

| Metric | Standard 8-Neighbor Blob | Dual-Grid 4-Corner Autotiler |
| --- | --- | --- |
| Unique sprites per cliff tier | 47 tiles (often 100+ w/ variants) | **15 non-empty tiles** (16 incl. empty; only ~10–12 drawn if straight/outer share lit faces) |
| Rounded jagged corners | Hard to draw seamlessly; pixel stair-stepping | **Effortlessly organic** — corners curve right across cell boundaries |
| Collision alignment | Exact tile edge looks boxy | Exact logical `.Cliff` cells sit *inside* the cliff mass while rim faces overhang smoothly onto visual edge |
| Variant scalability | Adding 1 variant = 47 new sprites | Adding 2 variants for straight faces = **+4 sprites** (huge payoff!) |

### 4.2 Dual-Grid Bitmask Layout (4 Corners Around Dual Cell `(dx, dy)`)

For each dual cell `(dx, dy)` in `0..MAP_W` × `0..MAP_H`, read the 4 surrounding logical cells (treating out-of-bounds as `.Cliff` so map edges seal cleanly as towering canyon walls!):

```text
  (dx-1, dy-1)   (dx, dy-1)
      NW (1)       NE (2)
          \       /
           [Dual]          mask = (NW?1:0) | (NE?2:0) | (SE?4:0) | (SW?8:0)
          /       \
      SW (8)       SE (4)
  (dx-1, dy)     (dx, dy)
```

| Mask | Corners Raised (`.Cliff`) | Visual Role in Isometric Projection (`NW = Up-Right` or `North`) |
| ---: | --- | --- |
| `0` | None | Skip (open plateau) |
| `1, 2, 4, 8` | Single corner | **Outer convex spur** (rocky promontory jutting onto plateau; tall shadowed face on `S/E` sides!) |
| `3, 6, 9, 12` | Adjacent pair (edge) | **Straight terraced cliff wall** — *give the South/SE facing pair 3+ random variants to kill repetition!* |
| `7, 11, 13, 14` | Three corners | **Inner concave cove** (dramatic pocket corner where Bastion walls can anchor tightly!) |
| `5, 10` | Opposite diagonal | **Saddle / twin rock outcrop** (or resolve cleanly to two separated outer spurs so pathfinding never looks ambiguously bridged) |
| `15` | All 4 corners | **Solid cliff plateau top** (flat sunlit red-ochre/alpine rock mesa cap with subtle strata cracks & cliff-rim pines) |

### 4.3 Making Isometric Cliffs Look Monumental (Not Paper-Thin)

1. **Exact Projection Match:** Author every cliff sprite on the exact FactoryTower diamond footprint (`HALF_W = 56`, `HALF_H = 30`, full tile width `112 px`, diamond height `60 px`) — rendered at **2× resolution (`224×240+` px)** so mipmaps stay razor-sharp at Scale 1 close-up.
2. **Vertical Extrusion Skirt (`68–96 px`):** South-facing / camera-facing cliff cases (`S`, `SE`, `SW` edges) must include a tall **layered basalt/red-ochre sedimentary wall skirt** dropping down cleanly to the `elevation = 1` base plane, painted with horizontal strata bands and vertical fracture crevices.
3. **Directional Golden-Hour Lighting:** Keep one strict global light direction matching our building sprites (`core.png`, `smelter.png`, `wall.png`): **warm sunlit top mesa rims & West/NW facets**, **cool slate-blue shadowed East/SE vertical faces** (echoing `2A + 2B`).
4. **Grounded Contact & Talus/Scree Decals:** Automatically stamp **soft dark ambient occlusion shadow aprons** and **scattered talus/scree rubble decals** along the base tiles immediately below every cliff face (`cell(x, y+1)` / `cell(x+1, y)` where `terrain == .Ground`). That single layer sells massive geological weight — just like *Age of Empires II: DE* and *They Are Billions*.
5. **Depth Sorting:** Insert Dual-Grid cliff sprites into the **exact same back-to-front isometric sort key (`wx + wy`)** as buildings, walls, and trees! That ensures a player building placed right behind a north cliff or right in front of a south cliff always occludes properly.
6. **Multi-Tier Canyon Terraces (Phase 2+):** For `elevation = 3` background canyon ridges behind the map edge, simply run the exact same 15-case autotiler shifted upward by `-1 × CLIFF_HEIGHT_PX` — zero new code, instant monumental canyon backdrop!

---

## 5. Props, Silhouettes & Environmental Storytelling

Even the best ground splat shader feels sterile without organic vertical silhouettes framing the factory.

### 5.1 Bridson's Fast Poisson-Disk Sampling (`O(N)`)

Pure `rand()` scattering puts two pines overlapping and leaves bald voids next to them. **Robert Bridson's 2007 Fast Poisson-Disk Sampling** guarantees a minimum separation radius `r` between every prop in linear `O(N)` time:

- Maintain a tiny background acceleration grid with cell size `r / sqrt(2)`.
- Seed an active list with 1–3 initial points; pick an active point, generate `k = 30` random candidates in the annulus `[r, 2r]`.
- Accept candidates that stay inside bounds and clear all existing neighbors in the surrounding `5×5` acceleration cells; retire the active point if all `k` fail.
- Run **3 layered density passes** with different radii:
  1. **Large Alpine Conifers (`r = 1.6..2.4` tiles):** Dense clusters on dead plateau corners, cliff-top rims (`elevation = 2`), and far riverbank overlooks.
  2. **Medium Boulders & Rock Outcrops (`r = 1.8..3.0` tiles):** Concentrated near cliff talus bases, river bends, and zone edges.
  3. **Low Environmental Details / Decals (`r = 0.9..1.4` tiles):** Grass tufts, scree piles, driftwood along gravel bars, small alpine shrubs.

### 5.2 Suppression & Auto-Clearing Rules (Zero Gameplay Friction)

A prop is **visually rich yet mechanically invisible** to factory logistics — keep the prop layer deterministic from the sector `seed` (or in a lightweight `Vec<Prop>` in `app/` generated purely from `(seed, World)`):

- **Hard suppression masks** (never spawn tall props here):
  - Core `3×3` pad + `r = 4` buildable halo
  - All ore patch cells + `1`-tile mining ring around them
  - Main Ford crossing lanes (`y` corridor connecting East breach to Bastion choke)
  - Inside `.River` deep channel (allow only flat wet bank boulders / driftwood on gravel lips!)
- **Dynamic build clearance:** In the renderer, skip any decorative prop whose tile `(tx, ty)` now has `cell.build != .Empty` (and optionally trigger a quick dust puff when clearing on placement!). Zero simulation bloat, instant Factorio-like responsiveness.
- **Directional Cast Shadows:** Composite our existing soft `TEX_SHADOW` ellipse shifted along the exact same golden-hour vector as `smelter.png` / `wall.png` — anchors every pine tree and boulder directly into the ground.

---

## 6. Concrete Blueprint for FactoryTower (Narrow Phase 1 → Scale Up)

### 6.1 Exact Minimal Custom Asset Kit (100% Agent-Generated, Zero Stock Packs)

All assets follow our locked `2A + 2B` realistic near-future Alpine-Canyon art style (`docs/visual-direction.md`, D-020), matching `terrain_zone1.jpg` palette and golden-hour lighting direction:

#### Phase 1 Core Kit — Replaces `terrain_zone1.jpg` (~21 Textures Total)

| Category | Asset | Count | Format / Size | Notes |
| --- | --- | ---: | --- | --- |
| **Seamless Ground** | `ground_alpine_grass.png`, `ground_quarry_dirt.png`, `ground_ochre_scree.png`, `ground_river_gravel.png` | 4 | `512×512` seamless RGBA (`A` = height hint) | Mipmapped, `repeat_mip_sampler`. Covers full `2A` alpine + `2B` canyon palette. |
| **Macro Noise** | `noise_macro.png` | 1 | `256×256` seamless grayscale | Procedural or baked low-freq fBm for world-space tint breakup (eliminates Scale 3 tiling). |
| **Animated Water** | `river_caustics.png` | 1 | `512×512` seamless RGBA | Dual-scrolled in WGSL over turquoise river mask for shimmering rapids & bank foam. |
| **Modular Cliffs (Dual-Grid)** | `cliff_ochre_01..15.png` (can start with **12–15** cases + 2 extra straight South-face variants later) | 15* | `224×240` matted RGBA PNG (`2×` iso diamond) | *Authored on exact `HALF_W:HALF_H = 56:30` grid projection; vertical strata skirt `~80 px`, cool shadowed E/SE faces, warm sunlit top rim.* *(Tip: pack into one `2048×1024` `cliff_atlas.png` for a single GPU draw batch!)* |
| **Ore Vein Decals** | `ore_iron_vein.png`, `ore_coal_vein.png`, `ore_copper_vein.png`, `ore_crystal_vein.png` | 4 | `256×256` matted RGBA PNG | Replaces single generic `TEX_ORE_VEIN` tint; high-contrast crystalline/metallic readability at Scale 3 zoom. |
| **Hero Props (Alpha)** | `prop_pine_a.png`, `prop_pine_b.png`, `prop_boulder_a.png`, `prop_boulder_b.png` | 4 | `192×256` / `160×128` matted RGBA PNG | `2A` alpine conifers + weathered granite/ochre boulders with soft base contact. |
| **Ground Decals** | `decal_scree.png`, `decal_cracks.png`, `decal_tuft.png` | 3 | `256×128` matted RGBA PNG | Scattered around cliff bases, plateau flats, and gravel bars to break up terrain seams. |

*(Phase 1 total: ~18–21 bespoke textures/atlases — note packing the 15 Dual-Grid cliffs into 1 atlas reduces GPU binds to **1 texture** and **1 batch**!)*

#### Phase 2 Polish Kit (Scale Up After Phase 1 Passes Visual Bar)

- `+2–3` alternate straight South/SE cliff wall variants & eroded buttresses (breaks up long canyon walls)
- `2×2` and `4×4` multi-tile ground patch decals (Factorio style: rock ledges, dry stream beds, mossy alpine depressions)
- Additional biome ground palette pack (**pure `2B` Red-Ochre Canyon Sector** vs. **high-altitude `2A` Snowline Alpine Pass**) — **reuses the exact same shader and generator code!**
- Riverbank driftwood, shallow ford stepping boulders, subtle ambient mist/water spray particles
- Optional **2-tap stochastic/hex texture bombing** inside `fs_terrain` for giant `96×64`+ megabase sectors

### 6.2 Clean `sim/` vs. `app/` Architecture Split

| Layer | Responsibility | Key Files / Functions |
| --- | --- | --- |
| **`sim/` (Pure Deterministic Blood, zero GPU/OS deps)** | Seeded PRNG (`SplitMix64` / `PCG32`), integer/fixed-safe noise, `generate_sector(seed: u64, width: u64, height: u64) -> World`, macro skeleton (`Core`, Bastion choke, river spline + Ford flattener), warped spot-noise ore patches, **playability validator** (BFS connectivity, Core pad clearance, min ore counts, choke width), deterministic retry loop. | Add `sim/rng.blood` (or reuse Blood `noise` pkg if pure & deterministic) + `sim/worldgen.blood`; keep `World.new_zone1_demo()` calling `generate_sector` or legacy preset for stable regression tests. Add `sim/worldgen_tests.blood` (`verify.property` across 100+ seeds). |
| **`app/` (Native Vulkan `wgpu-native` + `SDL3`)** | Build GPU `splat_tex` (`RGBA8Unorm`, `192×128` smooth upsampled from `sim` grid) + `river_mask` (`RGBA8Unorm`) + `macro_noise_tex` once on sector load; add 2 lightweight WGSL pipelines (`terrain_splat_pipe` & `river_pipe`) alongside existing `alpha_pipe` / `additive_pipe`; compute **Dual-Grid 4-bit cliff mask** (`cliff_atlas.png` quads sorted into `wx + wy` stream); run **deterministic Bridson Poisson-disk prop scatter** keyed by `(seed, tx, ty)` with build-clearance suppression; render ore vein sprites, decals, directional shadows, and existing buildings/belts/items on top! | `app/gpu25d.c` (new `terrain_splat_pipe`, `river_pipe`, `ft_upload_terrain_maps`, atlas UV lookup), `app/terrain_vis.blood` (Dual-Grid mask builder, Poisson-disk props, decal layer), `app/engine.blood` (toggle `--legacy-terrain` fallback until parity passes headless `--screenshot`). |

> **Critical Migration Rule (Low Risk):** Keep `terrain_zone1.jpg` wired behind a temporary `--legacy-terrain` flag during Phase 1 development. Compare headless `--screenshot` captures side-by-side (`Zoom Scale 1`, `Scale 2`, `Scale 3`, and 3 different seeds) until the procedural Alpine-Canyon terrain **clearly matches or beats `terrain_zone1.jpg`** on silhouette drama, river readability, cliff weight, and zero visible tiling!

### 6.3 Recommended Rollout Steps

1. **Step 1 (`sim/`):** Implement `sim/worldgen.blood` + `sim/worldgen_tests.blood` (deterministic seeded `48×32` Alpine-Canyon generator + BFS playability validator over `100` random seeds). Keep the existing factory simulation tests passing.
2. **Step 2 (Custom Assets — Narrow):** Generate the 4 seamless ground textures, `noise_macro.png`, `river_caustics.png`, and the `cliff_atlas.png` (15 Dual-Grid cases on `56:30` iso angle) in `2A + 2B` style.
3. **Step 3 (`app/` Terrain & River Shader):** Add `terrain_splat_pipe` + `river_pipe` in `app/gpu25d.c` (renders ground plateau + animated turquoise river gorge & shallow Fords cleanly in 2 draw calls).
4. **Step 4 (`app/` Dual-Grid Cliffs & Props):** Add Dual-Grid cliff autotiler + talus/scree decals + Poisson-disk pine/boulder scattering with auto-clear on build. Verify depth sorting behind/in front of buildings & bridges.
5. **Step 5 (Visual Gate & Scale-Up):** Inspect headless `--screenshot` renders across 3 seeds × 3 zoom levels (`Scale 1 → 3`). Once approved, retire `terrain_zone1.jpg` as default and expand to Biome `2B` Canyon Ironworks & larger `96×64` multi-zone sectors!

---

## Primary Sources & References

1. **Factorio Friday Facts #199 — The story of tile transitions** (multi-tile sizes `1×1 / 2×2 / 4×4`, edge transition logic):
   https://www.factorio.com/blog/post/fff-199
2. **Factorio Friday Facts #214 — Concrete rendering** (two-layer material + detail textures, runtime alpha-masked transitions):
   https://www.factorio.com/blog/post/fff-214
3. **Factorio Friday Facts #219 — Cliffs** (procedural cliffs as strategic terrain barriers & 4×4 grid alignment):
   https://www.factorio.com/blog/post/fff-219
4. **Factorio Friday Facts #390 — Noise expressions 2.0** (coherent basis noise, fractal octaves, spot noise for ore patches):
   https://www.factorio.com/blog/post/fff-390
5. **Factorio Friday Facts #401 — New terrain, new planet** (ridge-based plateaus, canyons, coherent defensive cliffs, starting-area masks):
   https://www.factorio.com/blog/post/fff-401
6. **Amit Patel (Red Blob Games) — Polygonal Map Generation for Games** (Voronoi/Delaunay elevation, downhill river accumulation, moisture biomes):
   https://www.redblobgames.com/maps/polygon-map-generation/
7. **Amit Patel (Red Blob Games) — mapgen4** (oblique 3D/2.5D terrain shaping & interactive watershed rivers):
   https://www.redblobgames.com/maps/mapgen4/
8. **BorisTheBrave — Marching Squares, Dual Grids & Quarter-Tile Autotiling:**
   - https://www.boristhebrave.com/docs/sylves/1/articles/marching_squares.html
   - https://www.boristhebrave.com/2021/12/29/2d-marching-cubes-with-multiple-colors/
   - https://www.boristhebrave.com/2022/01/03/resolving-ambiguities-in-marching-squares/
   - https://www.boristhebrave.com/2023/05/31/quarter-tile-autotiling/
9. **Inigo Quilez — Domain Warping** (`fbm(p + fbm(p))` organic terrain distortion):
   https://iquilezles.org/articles/warp/
10. **Inigo Quilez — Texture Repetition** (UV offset / stochastic bombing to eliminate visible ground tiling):
    https://iquilezles.org/articles/texturerepetition/
11. **Robert Bridson (2007) — Fast Poisson Disk Sampling in Arbitrary Dimensions** (`O(N)` blue-noise prop scattering, SIGGRAPH Sketch):
    https://www.cs.ubc.ca/~rbridson/docs/bridson-siggraph07-poissondisk.pdf
12. **F. Kenton Musgrave — Ridged Multifractal Terrain** (*Texturing & Modeling: A Procedural Approach*, `1.0 - abs(signal)` sharp ridge folding & multifractal feedback).
13. **Oskar Stålberg** — Dual-grid autotiling talks & *Townscaper* grid topology (half-cell offset corner lookup yielding organic silhouettes with minimal art).
14. **Comparative strategy/factory map pipelines:** *Age of Empires II* (dimetric elevation, cliff overlays, RMS templates), *They Are Billions* (chokepoint & resource-ring patch generation), *Mindustry* (noise ore blobs & lane-preserving canyon sectors), *RimWorld* (biome-driven rivers, hills & mineral strata).
