# Game Design Spec (Living Document)

> Tracks settled gameplay pillars and open questions. Updated one step at a time as we align visually.

---

## Settled Pillars

### Scale Progression
Automation is what carries the player smoothly across three scales within a run — the core replayability loop:
1. **Phase 1 — Tight & Tactical (~15–30 buildings):** Start in a compact quarry. Every smelter, track, and turret counts.
2. **Phase 2 — Sector Fortress (~50–150 buildings):** Automation frees the player to bridge natural barriers (rivers/cliffs), claim richer ores, and weave specialized turret lines.
3. **Phase 3 — Frontier Megabase (hundreds of buildings):** High-speed supply buses, blueprints/automation tools, and multi-front fortified ridges defending heavy siege waves.

### Tower Defense Rhythm
**Expandable Frontier Pockets built on Pure Wave Defense** *(see `design/diagrams/frontier-expansion-loop.html`)*:
- **Core Loop:** Clean, telegraphed siege waves with visible approach routes and wave pacing (NOT Factorio Deathworld's passive pollution-aggro map).
- **Player-Paced Expansion:** The map consists of natural terrain pockets separated by barriers (e.g., turquoise river gorge, mountain ridges). Whenever the player's factory is ready for richer ore tiers and more space, they bridge the barrier, claim the next pocket, and push their frontline wall outward — turning yesterday's frontline into safe inner factory floor.
- **Build Advantage:** Our first playable milestone only needs **Phase 1** (one pocket + wave engine) to be complete and fun; expansion layers cleanly on top of the exact same wave/pathing core.

### Logistics & Ratio Math
- **[Build and inspect machines](machine-interaction.md)** — Aim at the foundation, line up physical ports and follow cargo through the factory. Miner output depends on how much of its 2×2 footprint covers one resource.
- **[Read the line by watching it](decisions.md#d-030--read-the-line-by-watching-it)** — Follow cargo around a bend and through a split. See gaps close behind a blocked machine and open as it clears. A busy smelter with ore waiting should look different from one waiting for ore or holding a plate it cannot send.
- **Exact rates.** Use integer simulation ticks and show exact capacities in items per minute, including [fractional rates at partial miner coverage](machine-interaction.md#choose-miner-coverage). Players can match supply to demand before building.
- **In-Place Belt Tier Upgrade (`1× / 2× / 4×`):**
  - **Tier 1 — Quarry Steel-Apron Conveyor (`60/min` default):** Heavy steel plates built for outdoor quarry routes.
  - **Tier 2 — Reinforced Alloy Trough (`120/min`):** Faster twin-drive steel channel.
  - **Tier 3 — Mag-Track Pallet Rail (`240/min`):** Dark ceramic rail + cyan mag-guide carrying color-coded pallets for high-readability late-game buses.

### Production Chain Depth & Open Scope
- **Ramping Chain Depth (`Lean → Deep`):**
  - **Phase 1** starts **Lean** (2–3 steps, e.g. `Ore → Plate → Shells`) so players get into live wave defense within minutes and can do fast mental math.
  - **Phase 2–3+** naturally opens into **Deep Industrial** chains (shared intermediates like steel, wire, chips, casings, alloys) feeding both high-tier defenses *and* factory expansion / research.
- **No Artificial Scope Ceiling (`2h / 10h / 100h`):**
  - We design systems to be **open-ended and extensible** rather than hard-capped to a tiny fixed scope.
  - A tight **Phase 1–2** slice can stand on its own as a crisp 2-hour game, while the same underlying simulation cleanly scales to 10h or 100h of deeper tiers, zones, biomes, and endgame automation if we choose to keep expanding it.

### Power Grid & Energy Weapons Tradeoff
- **Production uses Power:** Miners, smelters, assemblers, and infrastructure draw steady power (ramping from starter Core power → Coal Boilers → Cliffside Hydro-Turbines on river gorges → high-tier reactors).
- **Power-Only Weapons ("Power as Ammo"):** Energy turrets (e.g., Arc Pylon, Beam/Laser turrets) require **zero ammo belts** — making them fast to deploy on tight cliffs or emergency flanks — but draw **huge power spikes** while firing.
- **Strategic Risk & Reward:**
  - **Belt-Fed Kinetic/Ordnance Turrets:** Harder to wire with belt logistics, but **brownout-proof** (a saturated belt keeps firing even if power dips).
  - **Power-Fed Energy Turrets:** Minimal logistics footprint, but over-relying on them without enough generation and **Capacitor/Battery Banks** risks a **brownout spiral** that stalls both production and energy defenses mid-wave.

### Combat Roles & Readability
*(See `design/diagrams/combat-roles-showcase.html`.)*

Each turret role creates a distinct **visual projectile signature** (readable even at Scale 3) and a distinct **factory supply pull**:

| Role | Visual Signature | Counters | Factory / Supply Pull |
|---|---|---|---|
| **Twin Autocannon** | Rapid amber tracers | Fast Swarm Skitter-Drones | High-volume cheap iron shells — tests raw belt saturation |
| **Arc Discharge Pylon** | Cyan chain-lightning | Shielded Striders & packs (slow/strip) | **Power-only ("power as ammo")** — zero belts, spikes power grid & capacitors |
| **Siege Mortar** | Arcing orange HE shells | Armored Tracked Crawlers (AoE) | Multi-ingredient explosive shells; fires over cliffs & walls |
| **Heavy Rail Lance** *(Phase 2–3)* | Piercing violet-white beam | Towering Wall-Breaker Bosses | Hybrid: deep-chain precision rounds + heavy power draw |

*(Data-driven foundation — easily expandable later with flamethrowers, anti-air flak, cryo towers, artillery, etc.)*

### Progression, Unlocks & Win/Loss Loop
- **Two-Way Hybrid Research Loop** *(see `design/diagrams/progression-loops.html`)*:
  - **Outbound:** Your factory crafts and belts **Ammo** outward to the bastion wall.
  - **Inbound:** Belt **Enemy Salvage Cores** from the frontline to the Tech Assembler. Combine them with plates and deliver the resulting Tech Packs to the Core Lab for research.
  - Creates a true two-way logistics network where factory production and frontline combat directly feed each other.
- **Construction:** Spend [shared Core stock](decisions.md#d-033--central-core-storage-and-recovery) anywhere. Dismantling refunds the build cost and sends loose cargo back to the Core for outbound belts. Enemy destruction loses both.
- **Loss Condition:** Only losing the **Central Core** triggers defeat. If supplies run out, the player decides whether to restart.
- **Win Condition:** Clearing/securing all active frontier zones/breaches on the map (or completing the Frontier Milestone), with an option to keep expanding.
  - *Long-term vision:* Scaling this naturally into conquering an entire **globe** of selectable size (`2h` small moon → `100h` giant world) and eventually supplying new planets from conquered ones — tracked separately in [long-term-vision.md](long-term-vision.md) and **out of scope for Phase 1**.

---

## Open Questions

### Step 9 — Scoping the Phase 1 Playable Slice & Setting Up Blood *(Next Up)*
- Agree on the exact, crisp **Phase 1 Visual Vertical Slice** (smallest playable build that already feels like *our game*: 2.5D tilted grid, 1 pocket, T1 Roller-Troughs, Iron/Coal → Smelter → Ammo Press, Power + Capacitor Bank, Twin Autocannon + Arc Pylon, telegraphed waves, salvage return, ultra-clean HUD).
- Install **Blood** (`https://github.com/anomalyco/blood`), read its skill, and verify what rendering & UI tools Blood gives us before writing the first line of code.
