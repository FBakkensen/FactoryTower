# Phase 1 Playable Vertical Slice (Living Spec)

> The smallest playable version that genuinely feels like **our game** — built visually one section at a time before we set up Blood and write code.

## Scope Goal
One complete, replayable **Zone 1 Starting Pocket** (Scale 1: Tight & Tactical) featuring our `2A + 2B` grounded industrial look, 90° grid + 2.5D projection, steady-flow T1 Roller-Troughs, Power-vs-Ammo tension, Two-Way Salvage Drones, and Ultra-Clean HUD.

---

## 9A · Frontline Salvage Collection — **Settled (D-013)**
- **Building:** **Scavenger Drone Bay** (placed behind the bastion wall).
- **Behavior:** Dispatches flying industrial scavenger drones across a wide frontline sweep radius. Drones pick up glowing **Enemy Salvage Cores** dropped by defeated mechs, fly back over walls, and output them onto a connected **return Roller-Trough** heading back to the Tech Assembler.
- **Why in Phase 1:** Makes combat immediately lively, avoids ground-collision clutter, and gives a clean foundation for repair/construction drones in later phases.

---

## 9B · Phase 1 Building Roster & Base-12/60 Ratios — **Settled Structure (Numbers Preliminary, Pending Balance Sim)**
*(Decision D-014: All placeholder numbers aligned to clean base-12 / base-60 factors (`6, 12, 24, 30, 36, 60, 72, 120, 240`). Final tuning will be validated later with a headless simulation harness.)*

- **Logistics:**
  - **T1 Roller-Trough** — `60 items/min` (`1/sec`, auto-bridges rivers/gaps) · `0 MW`
  - **Splitter / Merger** — divides cleanly (`60 → 30+30`, `60 → 20+20+20`, etc.) · `0 MW`
- **Resources & Production:**
  - **Ore Miner** — [2×2 footprint](machine-interaction.md#choose-miner-coverage) · `15/min` per iron or coal tile, up to `60/min` · `6 MW` at any coverage
  - **Blast Smelter** — `30/m Ore → 30/m Iron Plate` (`2×` = `1` full T1 Trough) · `6 MW`
  - **Ordnance Press** — `60/m Plate → 60/m Shells` · `12 MW`
  - **Tech Assembler** — `24/m Plate + 12/m Salvage → 12/m Tech Pack` · `12 MW`
- **Power (Base-12 `MW` Grid):**
  - **Central Core** *(pre-placed)* — `+24 MW` backup power, built-in **Core Lab** and [construction stock with adjustable intake limits](decisions.md#d-033--central-core-storage-and-recovery). Three belt ports per side accept deliveries or return recovered cargo according to belt direction.
  - **Coal Boiler** — `30/m Coal → +72 MW` steady (`72` divides cleanly by `2, 3, 4, 6, 8, 9, 12, 18, 24, 36`!)
  - **Capacitor Bank** — stores `720 MJ`, discharges up to `+36 MW` surge (~20–30s wave buffer)
- **Defense & Salvage:**
  - **Bastion Wall** — heavy sloped ferro-steel armor block · `0 MW`
  - **Twin Autocannon** — `12/m` or `15/m` Shells (`5×` or `4×` per full `60/m` line) · `0 MW` *(brownout-proof)*
  - **Arc Discharge Pylon** — **Power as Ammo** (`0` belts · `2 MW` idle / `24 MW` firing spike)
  - **Scavenger Drone Bay** — `2` flying salvage drones → outputs Enemy Cores onto return trough · `6 MW`

---

## 9C · Starter Pocket Map & First 5 Waves — **Settled**
*(Visual layout & wave curve: `design/diagrams/phase1-map-and-waves.html`.)*

- **Opening.** [Launch and confirmed restart](decisions.md#d-029--reuse-settings-from-debugging-to-gameplay) give the player a Central Core and Bastion Wall. The player builds all production and transport.
- **Map.** The Alpine-Canyon starter pocket sits inside a [generated 128×96 world](STATUS.md#generated-core-sites) on a 90° grid with a 2.5D isometric view.
  - **West.** Central Core (`+24 MW` backup + built-in Lab). The seed places two iron deposits and one coal deposit outside the starting square, all reachable by flat belt.
  - **East Chokepoint:** Natural basalt cliffs + turquoise river gorge with a stone ford funneling waves into one clean Bastion Line.
  - **Beyond the River:** Visible Zone 2 preview (Copper + Arc Crystal) + Wave Breach Gate.
- **Wave Pacing (D-015):** **Player-triggered "Send Next Wave"** button — build and optimize at your own pace, then launch the next wave whenever you're ready (optional timer/auto-wave mode can be added later).
- **Wave 1–5 Arc:**
  1. **Wave 1 — First Contact (`8×` Skitter-Drones):** Teaches Iron → Smelter → Ammo Press → Twin Autocannon.
  2. **Wave 2 — Swarm Surge (`20×` Skitter-Drones):** Tests belt saturation, Coal Boiler (`+72 MW`), and first Scavenger Drone Bay.
  3. **Wave 3 — Shielded Push (`14×` Skitters + `4×` Shielded Striders):** Introduces shields requiring Arc Discharge Pylons → first wave-time power spike & Capacitor test.
  4. **Wave 4 — Salvage Rush (`20×` Skitters + `8×` Shielded Striders):** Sustained dual threat; Drones return salvage to the Tech Assembler, which supplies Tech Packs to the Core Lab.
  5. **Wave 5 — Breacher Siege (`1×` Armored Breacher + Escort Pack):** Phase 1 climax testing sustained ammo flow, Capacitor reserve, and wall durability. Clearing Wave 5 + completing Bridge research unlocks the **Zone 2 River Bridge** (Phase 1 victory / expansion milestone!).

---

## Phase 1 "Done" Criteria (When We Start Building)
- [ ] Deterministic integer-tick simulation core verified by headless tests (`blood test`)
- [ ] 90° tile placement + auto-bridging + 2.5D tilted/isometric viewport with smooth zoom
- [ ] All 10 Phase 1 machines + T1 Roller-Troughs + Splitters + Bastion Walls working cleanly
- [ ] Power grid + Capacitor wave-surge & brownout mechanics working visibly
- [ ] Two-way loop: Ammo out → Scavenger Drones collect Enemy Salvage Cores → Tech Assembler makes Tech Packs → belt packs to Core Lab
- [ ] Ultra-Clean default HUD with on-demand ratio inspector popups + "Send Next Wave" button
- [ ] Playable Wave 1–5 arc with Core loss state & Zone 2 Bridge unlock victory state
