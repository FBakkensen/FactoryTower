# Factory & Tower-Defense Simulation Architecture Research

> Engineering reference synthesized from **Factorio** (Wube Software *Friday Facts*), **Mindustry** (`Anuken/Mindustry`), **Dyson Sphere Program** (`CargoPath` / `PowerSystem`), and classic Tower Defense headless balance tooling — tailored to **FactoryTower** (Blood).

---

## 1. Deterministic Fixed-Tick Factory Simulations

### 1.1 Fixed Timestep & Avoiding Floating-Point Drift

Top factory games completely decouple simulation time from render frame rate and lock game logic to a **fixed tick rate** (typically **60 TPS / UPS**):

- **Factorio (FFF #50, #52, #55):** Runs a strict **60 UPS** lockstep simulation. Early on, Wube expected IEEE-754 floating-point math to be the primary cause of desyncs; in practice, the worst culprits were **non-deterministic iteration/sorting order** (unstable sorts on equal keys, hash-map iteration) and **platform-specific transcendental math** (`sin`/`cos`/`atan2`). Wube eliminated these via custom deterministic math routines, strict tie-breaking comparators, and **1/256-tile fixed-point integers** for world/belt coordinates.
- **Why pure integer / fixed-point wins for factory math:** Even when floats stay deterministic on one CPU, accumulating `0.1` or `1/60` per tick introduces fractional rounding drift over thousands of ticks (causing "59.98 items/min" or flickering throughput readouts). Integer ticks and sub-tile coordinates avoid floating-point drift. Verify conservation and long-run ratios separately.
- **Crafting Progress Carryover:** When a machine runs under variable speed (e.g., brownout scaling or speed boosts), avoid truncating leftover progress to `0` at craft completion. Carry remainder progress into the next craft cycle (`progress -= craft_cost`), and finish or preserve state cleanly on recipe changes so machines neither lose fractional throughput nor allow toggle-duplication exploits.

### 1.2 Exact `items/min` Ratios in Integer Ticks (Base-12 / Base-60 Divisibility)

A classic lesson comes directly from **Factorio FFF #276 (*Belt item spacing*)**:

- Originally, Factorio's belt item spacing was **9 pixels** on a **32-pixel** (256 sub-unit) tile. Because `9` does not divide `32`, yellow belts delivered an awkward **`13.33 items/sec`** and belt item counters flickered between 6 and 8 items on a compressed tile.
- Wube changed item spacing to **8 pixels** (`64 / 256` sub-units → exactly **4 items per tile**). With speeds of `8 / 16 / 24` sub-units/tick at 60 TPS, throughput snapped to exact integers: **`15 / 30 / 45 items/sec`** (`900 / 1,800 / 2,700 items/min`), eliminating counter jitter and messy ratios.

At **60 TPS**, one minute is exactly **`3,600` ticks** (`2⁴ × 3² × 5²`), which has **45 integer divisors** — including every base-12 and base-60 factor (`1, 2, 3, 4, 5, 6, 8, 9, 10, 12, 15, 18, 20, 24, 30, 36, 40, 45, 60, 72, 90, 120, 180, 240, 360`). Any rate $R \text{ items/min}$ that divides `3,600` executes on an **exact integer tick cadence** $T = 3600 / R$ with zero drift and zero floating-point division.

### 1.3 High-Performance Belt Representations (Scale 1 → Scale 3)

Three proven belt architectures dominate the genre. Each trades implementation simplicity against megabase (Scale 3) cache efficiency:

| Game | Core Structure | How Items Move | Strengths | Scaling Bottlenecks |
|---|---|---|---|---|
| **Mindustry** (`Conveyor.java` / `ConveyorBuild`) | Per-tile parallel arrays (`ids[3]`, `xs[3]`, `ys[3]`, `len`) | Iterates backwards (`len-1` → `0`) per active tile; empty tiles call `sleep()` | Very simple to implement; handles lateral side-loading cleanly | Touches every occupied tile every tick; pointer chasing across tiles at megabase scale |
| **Dyson Sphere Program** (`CargoPath`) | Merged belt paths backed by a flat 1D `byte[] buffer` + `Cargo` pool; `BeltComponent` stores `(segPathId, segIndex, segLength)` | Shifts compact byte slots along the contiguous path; late-game **Pile Sorters** stack up to 4× items per slot | Cache-friendly flat arrays; stacking multiplies throughput without multiplying entities | Still scans occupied buffer segments; complex splitter trees force frequent path transitions |
| **Factorio** (FFF #176, #364) | Contiguous belts merged into logical **`TransportLine`**s storing **relative gaps** between items + head/tail terminal gaps | **Unblocked flow:** $O(1)$ — decrement head gap, increment tail gap; middle items untouched. **Blocked/backing up:** caches `last_positive_gap` index (monotonically decreasing invariant: *"once compressed, stays compressed"*) → amortized $O(1)$ | Decouples CPU cost from item count; connected components of lines update in parallel (FFF #364) without breaking determinism | More complex graph splice/split logic when placing, rotating, or deleting belts mid-line |

**Candidate for FactoryTower.** Compare per-tile updates with relative gaps on contiguous runs. Measure free flow, compression and topology edits at each scale before choosing a representation.

---

## 2. Power Grid & Capacitor/Brownout Modeling

Factory games do **not** simulate Kirchhoff's laws or AC/DC impedance. Instead, they group connected nodes into topological **Power Graphs** (Factorio FFF #115, Mindustry `PowerGraph.java`, DSP `PowerSystem`) and solve energy distribution in a single deterministic pass per tick.

### 2.1 Satisfaction Ratios & Proportional Slowdown

All three reference games use the same core scalar — the **satisfaction ratio** $S \in [0, 1]$:

$$S = \min\!\left(1,\; \frac{\text{Available Supply}}{\text{Total Demand}}\right)$$

- **Mindustry (`PowerGraph.distributePower`):** Sums `produced` across `producers` and `needed` across `consumers`. If `produced >= needed`, routes surplus to `chargeBatteries(excess)` and sets $S = 1.0$. If `produced < needed`, calls `useBatteries(deficit)` to pull stored energy; any remaining shortfall scales consumer efficiency by $S = (\text{produced} + \text{battery\_drawn}) / \text{needed}$.
- **Dyson Sphere Program (`PowerSystem.networkServes[i]`):** Computes a per-network multiplier `networkServes[i]`. Machines scale craft progress by `networkServes[i]`, and battery charging is strictly halted whenever `networkServes[i] < 1.0`.
- **Factorio (FFF #209):** Groups energy connectors by prototype for cache locality (over 2× faster updates in 0.16). Each entity maintains a small **internal energy buffer** equal to roughly 1 tick of consumption plus buffer slack; total grid demand is the sum of missing buffer energy across consumers.

### 2.2 Priority Tiers for Generation, Weapons & Capacitors

Strict tiered allocation prevents batteries from needlessly draining while generators idle, and controls who starves first during weapon spikes:

| Tier | Factorio Sources (Outputs) | Factorio Consumers (Inputs) | DSP Equivalents |
|---|---|---|---|
| **1 · Primary** | Free/passive (Solar, Fusion) | **Energy Weapons** (Laser Turrets) | Discharging Energy Exchangers |
| **2 · Secondary** | Fuel-burning (Steam / Boilers) | Standard Factory Machines | Standard Generators & Factories |
| **3 · Tertiary** | **Accumulators Discharging** | **Accumulators Charging** | Grid Accumulators (discharge last, charge only on surplus) |

**Critical Detail — Discharge Rate Cap vs. Stored Energy:**
In Factorio, an accumulator stores `5 MJ` but caps output at `300 kW`. A network can suffer a brownout *even when capacitors are 80% full* if instantaneous weapon spike demand exceeds $\text{Generation} + \sum \text{MaxDischargeRate}$. Modeling **both** energy capacity (`MJ`) and max discharge power (`MW`) creates genuine engineering depth: players must size capacitor banks for *peak burst wattage*, not just total wave duration.

### 2.3 Preventing Numeric Oscillation & Brownout Death Spirals

Three classic power-grid bugs appear in naive implementations:

1. **Buffer-Refill Demand Spikes (Factorio's known artifact):** If machines have oversized internal buffers that try to refill in a single tick after a dip, "Demand" spikes wildly on recovery and oscillates between 100% and 40%.
   - **Fix:** Cap per-tick consumer intake to the machine's **nominal rated draw** (`rated_power_per_tick`), or compute satisfaction directly from instantaneous active demand without multi-tick refill surges.
2. **Threshold Flicker (Generator / Backup Cut-In Oscillation):** Toggling backup generators or low-power cutoffs at a single threshold (e.g., `battery < 20%`) causes 1-tick rapid on/off chatter (`19% → on → 21% → off → 19%`).
   - **Fix:** Either scale smoothly via continuous satisfaction $S$, or enforce **hysteresis** (two thresholds: engage at `< 20%`, disengage at `> 80%`) for any binary state switch (such as low-power UI warnings or turret shutdown cutoffs).
3. **Fuel-Fed Blackout Soft-Lock vs. Readable Brownout Drama:** When coal miners and boilers both depend on the grid, a brownout reduces miner speed → less coal → less power → total `0 MW` dead-grid soft-lock (requiring manual hand-feeding).
   - **Fix:** Keep a **fuel-free baseline power source** (e.g., Central Core backup power) or guarantee a minimum satisfaction floor for starter power, so brownouts visibly punish throughput and weapon fire rate without forcing tedious manual restarts.
4. **Preventing Same-Tick Charge/Discharge Loops:** Never let batteries both charge and discharge in the same tick. Compute `net = supply - demand` once: only charge when `net > 0`, only discharge when `net < 0`. For inter-grid transfers (like Mindustry's **Power Diodes**), transfer only down a strict fill-percentage gradient (`source_fill > target_fill`) clamped to half the difference so two networks never slosh energy back and forth.

---

## 3. Headless Economy & Wave Balance Simulations

Spreadsheets catch static ratio mismatches (`2 smelters = 1 belt`), but **fail** on emergent combat and logistics dynamics: target-switching latency, overkill waste, projectile travel time, belt warm-up latency, buffer depletion mid-wave, and capacitor sag during overlapping bursts.

### 3.1 Architecture of a Headless Balance Harness

- **Zero-UI Fast-Forward Execution (Factorio `--benchmark` & CI tests, FFF #60/#62):** Run the exact production simulation loop without rendering, audio, or wall-clock throttling. A 5-minute wave scenario (`18,000` ticks) executes in milliseconds, enabling thousands of balance iterations per minute.
- **Scenario Blueprints + Bot Heuristics:** Test both:
  1. **Reference Player Layouts ("Golden Blueprints"):** Minimalist, intended, and overbuilt factory + turret layouts for each wave (e.g., "bare-minimum Wave 1 build", "greedy Arc-only build", "pure kinetic build").
  2. **Automated Strategy / Perturbation Sweeps (Monte Carlo):** Vary turret count, capacitor count, spawn jitter, targeting mode (`first`, `strongest`, `closest`), or ±10% enemy HP/speed to map survival cliffs and find brittle breakpoints.

### 3.2 Modeling Combat & Supply Curves Together

In a Factory-TD hybrid, combat balance couples **Effective HP (EHP)** directly to **Factory Throughput** and **Grid Energy**:

- **Armor & Shield Mechanics:**
  - *Flat Armor:* $\text{Dmg} = \max(\text{Raw} - \text{Armor},\; 1)$. Creates sharp counter roles — rapid low-damage kinetic tracers bounce off heavy armor, forcing explosive/piercing ordnance.
  - *Percentage Armor:* $\text{Dmg} = \text{Raw} \times \frac{K}{K + \text{Armor}}$. Smooth scaling without hard immunity.
  - *Shield Layers:* Absorb damage (optionally with vulnerability multipliers to Energy/Arc weapons and immunity or high resistance to Kinetic) before HP/Armor take hits, cleanly enforcing mixed-turret loadouts.
- **Coupled Ammo & Energy Budgets per Wave:**
  - **Ammo Budget:** $\text{Shells Required} = \sum_{\text{enemies}} \lceil \text{EHP}_i / \text{Dmg}_{\text{eff}} \rceil \times (1 + \text{OverkillFactor})$. Verify that `Belt Throughput × Wave Duration + Turret/Belt Buffer >= Shells Required`.
  - **Energy Spike Budget:** For energy weapons, verify both **sustained power** ($\text{Base Factory Load} + \text{Avg Firing Load}$) and **burst survival** ($\text{Capacitor Capacity} \ge (\text{Peak Load} - \text{Gen}) \times \text{Burst Duration}$ AND $\text{Gen} + \text{Cap Max Discharge} \ge \text{Peak Load}$).

### 3.3 Essential Metrics & Automated Sanity Invariants

Track these outputs per wave in headless runs:

- **Time-to-Kill (TTK) & Kill-Line Position:** Where along the path enemies die (target: 40–75% of killzone for healthy tension; >90% signals a leak cliff; <20% signals trivial overkill).
- **Minimum Grid Satisfaction & Capacitor Floor:** Lowest $S$ and lowest capacitor `%` reached during peak wave fire (catches hidden brownouts).
- **Ammo Buffer Delta:** Net change in buffered shells from wave start to wave end (distinguishes sustainable steady-state defense from buffer-draining collapse).
- **Economy Surplus / Salvage Yield:** Unspent materials and collected salvage per wave to verify research pacing without stalls or runaway snowballing.

Pair balance sweeps with **property-based & invariant assertions** (run in CI on every change):

1. **Item conservation.** Balance each item type separately, including recipe inputs, outputs and changes in stock (§4.2). Account explicitly for cargo on upgrades and removals.
2. **Energy Conservation:** $\text{Generated} + \text{CapDischarged} = \text{Consumed} + \text{CapCharged} + \text{Curtailed}$ (within exact integer bounds).
3. **No Deadlocks / Livelocks:** Closed belt loops, splitters with one blocked output, and back-pressured mergers never freeze unblocked branches or lose round-robin fairness.
4. **Determinism / Replay CRC:** Running the same seed + input log twice (or across save/load mid-run) yields an identical state hash every tick (Factorio FFF #62).

---

## 4. Actionable Takeaways for FactoryTower (Blood)

Below are concrete architectural defaults directly matched to FactoryTower's settled design (`D-004`, `D-008`, `D-009`, `D-014`, `D-015`, Phase 1 Slice).

### 4.1 Integer Tick & Fixed-Point Units (Base-12 / Base-60 Exactness)

Lock the simulation core to **60 TPS** (`3,600 ticks/min`) with **zero floats** in factory logistics, crafting, or power accounting:

- **Exact Machine Cadence Table (`3,600` ticks/min):**

  | Rate (`items/min`) | Exact Ticks / Item | Used By (Phase 1) |
  |---|---|---|
  | `240/m` | `15` | T3 Mag-Track Pallet Rail |
  | `120/m` | `30` | T2 Reinforced Alloy Trough |
  | `60/m` | `60` | T1 Quarry Steel-Apron Conveyor, Ore Miner at full coverage, Ordnance Press |
  | `30/m` | `120` | Blast Smelter, Coal Boiler fuel, 2-way T1 split |
  | `24/m` | `150` | Tech Assembler plate input |
  | `20/m` | `180` | 3-way T1 split (`60 → 20+20+20`) |
  | `15/m` | `240` | Twin Autocannon (4× per full T1 line) |
  | `12/m` | `300` | Tech Assembler output/salvage, Twin Autocannon (5× per T1 line) |

- **[Miner coverage](machine-interaction.md#choose-miner-coverage)** — Multiply the full cycle length in ticks by four before dividing by the covered resource tile count. Keep the [configured rate](../sim/balance.blood) in quarter items per minute for the preview. Preserve progress through power interruptions and rate changes.

- **Sub-Tile Belt Coordinates (`240` units/tile):**
  - Define `TILE_UNITS = 240` (`2⁴ × 3 × 5`, cleanly divisible by `2, 3, 4, 5, 6, 8, 10, 12, 15, 20, 24, 30, 60`).
  - [Cargo positions](../sim/cargo.blood) use thirds of a unit. One tile spans 720 thirds and a minimum gap between centres spans 240 thirds (80 units).
  - At 60/min, move four thirds per tick. A tile takes 180 ticks and a packed belt passes one item every 60 ticks. Use the same distance scale for turns and machine ports.
  - Use the simulation’s F3 settings for actual rates. Changing speed must preserve cargo, spacing and work in progress.

### 4.2 Logistics checks

[Design targets for D-030](decisions.md#d-030--read-the-line-by-watching-it). The [seed 0 line](../sim/flow_tests.blood) starts empty and uses normal placement and ticks. Startup counts describe this layout and build order.

**Two busy smelters deliver 60 plates in the second minute**

- Generate seed 0 at 128×96 with default rates. Cover iron in columns 47–48 and rows 40–41. Mirror the east-facing miner so its outlet sits at (48,41). Run east through splitter (50,41) and smelter A (53,41) to (56,41). Branch south at the splitter to (50,44), then east through smelter B (53,44) to (56,44). Both east-facing smelters occupy columns 53 and 54. Each sends plates through one belt in column 55. Run south down column 56 from row 41 through the merge at row 44 to the Core pad (56,46).
- With everything placed before tick 1, the first minute yields 60 ore, 41 plates made and 28 delivered. In the second minute no belt cargo waits.
- Add belt (51,41) just before tick 1,440 instead. The first minute yields 60 ore, 32 plates made and 18 delivered. In the second minute each of the five lower belts from (50,42) around the bend to (52,44) has at least one stationary item for 1,800 ticks in total. The belt at (56,43) records 1,740 such ticks.
- Over ticks 3,601–7,200 both runs mine 60 ore, make 30 plates per smelter at full utilization and deliver 60 plates at 60-tick intervals. Count a wait when the same item on a tile makes no progress for a tick. A queue can persist when supply equals demand.

**[Spacing tests](../sim/pitch_tests.blood) · Equal average rates can leave different gaps**

- After warm-up, a six-tile path through a bend holds 18 items at 60/min and nine at an even 30/min. At 30/min, feeding every 120 ticks gives 160 units between centres. Feeding pairs at offsets 0 and 60 every 240 ticks alternates 80 and 240 units. Both deliver 30 in 3,600 ticks.
- The paired test removes three pieces at irregular intervals and checks order, remaining positions and stock every tick. A separate half-fed line packs behind a stop and releases at belt capacity when reopened.
- Two saturated belts merging onto one belt alternate for 60 transfers in a minute. Check competition at machine ports separately, including a machine and a belt feeding the same tile.
- Facing splitters must never send pieces toward each other across their shared edge. With both side exits open, six ore-and-coal pairs arrive together or one tick apart in all four orientations. All 12 pieces reach a Core in each run, including separate checks with one shared exit or an exit opened after 180 ticks.

**Small buffers, reconnection and belt edits**

- With room for one ore per smelter, an adjacent splitter feeds either one 60/min smelter or two 30/min smelters. In both [flow tests](../sim/flow_tests.blood), the Core receives one plate every 60 ticks throughout the second minute.
- Remove the splitter’s only exit belt after tick 220 and restore it after tick 360. At default speed, ore enters the restored belt on ticks 361, 421 and 481, then every 60 ticks for three more transfers.
- The [position tests](../app/engine_tests.blood) reverse the second of two packed belts. Its three pieces stay in place at reversal. All six pieces of ore keep at least 80 units between centres, even across the shared edge. All six reach the Core when flow resumes. Removing the previous bridge span after a crossing also leaves cargo at deck height.

**Planned checks · [Exact rates and feedback](decisions.md#d-031--exact-rates-and-feedback) across systems**

- Replay identical inputs at different render rates. Compare tick traces with the HUD and effects. Interrupt machine inputs and outputs, reconcile inventory before and after each transfer and check that work advances only when eligible.
- When combat exists, verify the 360-tick shot intervals in the example, then interrupt ammo, targets and required power separately. Match shots to ammo use and flashes. Test a speed with fractional travel per tick over many bends. Compare cumulative enemy path distance and carried remainder against the exact rate over moving ticks.

**Checks across layouts and scales**

- Each tick, reconcile opening stock plus production against closing stock plus consumption and deliveries per item type. Include cargo in transit, buffered and in process exactly once.
- Rotate the balanced line and vary construction order. With adequate power, continuous supply and room for output, verify each layout sustains its rated throughput after warm-up (60 plates/min at default rates).
- Mirror junctions and vary placement order. With two continuously eligible peers, transfer counts should differ by at most one. Block and reopen each branch and verify the other keeps moving and fair sharing resumes.
- Replay identical inputs at default and changed rates. Compare state across runs and measure tick cost on longer lines and larger networks. Contiguous runs with relative gaps are one candidate from §1.3.
- Separately, watch normal-speed gameplay at play zoom without overlays. Follow cargo through turns and junctions. Compare visible queues, handoffs and machine activity with the tick trace.

### 4.3 Power Grid & Power-as-Ammo Brownout Model

Store power in **integer `kW`** and energy in **integer `kW-ticks`** (`1 MW = 1,000 kW-ticks/tick`, `1 MJ = 60,000 kW-ticks`), and satisfaction in fixed-point **`SAT_SCALE = 60_000`** (`0..60_000`):

- **Phase 1 Exact Integer Power Values:**
  - Central Core backup: `+24,000 kW-ticks/tick` (`+24 MW`, fuel-free anti-softlock floor!)
  - Coal Boiler: `+72,000 kW-ticks/tick` (`+72 MW`)
  - Capacitor Bank: `43,200,000 kW-ticks` (`720 MJ`), max discharge `36,000 kW-ticks/tick` (`+36 MW` → drains in **exact `1,200` ticks = `20.00 s`**)
  - Consumers: Miner `6,000`, Smelter `6,000`, Press `12,000`, Tech Assembler `12,000`, Drone Bay `6,000`, Arc Pylon `2,000` idle / `24,000` firing.
- **Recommended Single-Pass Tick Order (Zero Oscillation):**
  1. Sum `gen_supply` (Core `+24 MW` + active Boilers).
  2. Sum `total_demand` across active powered buildings (`Belt-fed turrets = 0 MW`, completely exempt!).
  3. Compute `net = gen_supply - total_demand`:
     - If `net >= 0`: set `satisfaction = SAT_SCALE` (`100%`), charge Capacitors up to `min(net, cap_max_charge_rate, cap_free_space)`.
     - If `net < 0`: pull `drawn = min(-net, cap_max_discharge_rate, cap_stored)` from Capacitors. Remaining supply is `gen_supply + drawn`. Compute `satisfaction = (supply * SAT_SCALE) / total_demand`.
  4. Advance every powered machine's integer `work_accum += satisfaction` (a machine completes one nominal tick of work per `SAT_SCALE`, cleanly carrying fractional remainder across brownout ticks!).
- **Design Lever — Unified vs. Turret-Priority Brownout:**
  - **Option A (Unified Satisfaction — recommended default for FactoryTower):** When Arc Pylons exceed generation + capacitor discharge, *both* factory machines and Arc Pylon fire rate drop proportionally to $S$. This makes the brownout immediately visible across the base (dimming/slowing smelters *and* sputtering arcs) while **Twin Autocannons keep firing at 100%** because their power draw is `0 MW` — maximizing the strategic contrast of `D-008`.
  - **Option B (Primary Weapons Tier, Factorio-style):** Arc Pylons take Tier 1 power first, starving Tier 2 factory production completely before Arc Pylons slow down. Easy to compare in headless sims before locking Phase 1 tuning.
- **Hysteresis for UI Warnings Only:** Trigger the HUD "BROWNOUT" alert when `satisfaction < 95%` and clear it when `satisfaction == 100%` for `30` consecutive ticks (`0.5 s`) so warning lights never flicker on 1-tick edge transitions.

### 4.4 Deterministic Testing & Headless Balance Suite in Blood

Leverage Blood's native **`blood test`**, **`provide` service injection**, **property-based testing**, and **model checking** from day one:

1. **Pure Simulation Core (`sim/`):** Zero calls to wall clocks, GPU/UI, or OS randomness. Inject a deterministic seeded PRNG and event sink via Blood's `provide` mechanism so identical seeds + player command logs produce bit-identical state hashes every run.
2. **Fast Unit & Exact-Ratio Tests (`blood test`):**
   - Run a `1 Miner → 2 Smelters → 1 Press → 4 Autocannons` chain at default rates for `3,600` ticks after reaching steady state and assert **exact** integer counts (`60` ore mined, `60` plates smelted, `60` shells pressed, `0` leaked/duplicated items).
   - Verify Capacitor drain under `2× Arc Pylon` spike (`+48 MW` firing vs `+36 MW` cap discharge + Core/Boiler supply) matches analytical tick duration to the exact tick.
3. **Property-Based Invariants:**
   - Generate random valid 90° belt graphs (mergers, splitters, loops, tier upgrades `T1→T2→T3`, mid-flow deletions) and assert:
     - **Strict item conservation** on every tick.
     - **Zero negative gaps / overlapping items** along each route, including handoffs.
     - **Progress/no-deadlock** on unblocked downstream paths.
     - **Strict energy conservation** and no simultaneous capacitor charge+discharge in the same tick.
4. **Headless Phase 1 Wave Balance Suite (Waves 1–5):**
   - Script 3–4 reference factory layouts per wave (Minimum Viable, Intended Balanced, Kinetic-Heavy, Arc-Heavy) and run Waves 1–5 headlessly at full CPU speed.
   - Assert quantitative design targets before locking numbers:
     - Wave 1 passes with 1 Miner + 2 Smelters + 1 Press + 2 Autocannons (`0` leaks).
     - Wave 3 (Shielded Striders) exposes kinetic-only weakness, passes with Arc Pylon + Capacitor Bank, and **fails or browns out** if Arc Pylons are spammed without a Capacitor Bank or Boiler.
     - Wave 4–5 salvage return rate sustains Tech Assembler + Bridge unlock without dead-time grinding.
     - Output compact CSV/summary tables of `TTK`, `kill_tile_max`, `min_satisfaction`, `min_cap_pct`, and `ammo_buffer_delta` so every balance tweak is verified in seconds.

---

## Primary Sources & References

- **Factorio Friday Facts (Wube Software):**
  - *FFF #50, #52, #55, #60, #62* — Lockstep 60 UPS determinism, custom math/sorting, automated integration tests, headless server & CRC state verification.
  - *FFF #115, #209, #421* — Electric network sub-graphs, prototype-grouped energy connector cache locality, multithreading tradeoffs.
  - *FFF #176* (*Belts optimization for 0.15*) — Contiguous `TransportLine` segments, relative gap-distance encoding, monotonically decreasing compression index.
  - *FFF #276* (*Belt item spacing*) — 1/256 fixed-point coordinates, aligning item spacing (8px / 64 sub-units) to tile geometry for exact integer throughputs.
  - *FFF #364* — Multithreaded transport-line groups preserving determinism.
- **Mindustry (`Anuken/Mindustry`):**
  - `Conveyor.java` (`ConveyorBuild`) — Parallel primitive arrays (`ids`, `xs`, `ys`, `len`), reverse iteration, empty-tile sleep.
  - `PowerGraph.java` — Single-pass `distributePower`, `chargeBatteries`, `useBatteries`, `getSatisfaction`, and Power Diode percentage-gradient bridging.
- **Dyson Sphere Program (Youthcat Studio):**
  - `CargoPath` & `BeltComponent` — Merged belt segments backed by flat byte buffers + item stacking via Pile Sorters.
  - `PowerSystem` (`networkServes[]`) — Network satisfaction scaling and strict exchanger/generator/accumulator priority tiers.
- **Tower Defense Headless Balance Postmortems:**
  - Headless fixed-tick simulation runners, Monte Carlo sensitivity sweeps, flat vs. hyperbolic armor curves, overkill/targeting latency metrics, and economy-vs-EHP curve verification.
