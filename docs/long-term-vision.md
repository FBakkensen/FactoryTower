# Long-Term Vision (Future Scope)

> **Status:** Explicitly **out of scope for now** (Phase 1 focuses on a rock-solid single-pocket vertical slice). Captured here so our architecture stays friendly to these ideas without adding early complexity.

---

## 1 · Conquer the Globe (Variable World Sizes)
- **Concept:** Instead of a flat infinite plane, each world is an actual **globe** made of connected frontier pockets/biomes.
- **Victory Condition:** You win a planet when you push outward, seal every breach, and **control the entire globe**.
- **Natural Run-Length Scaling (`2h / 10h / 100h`):**
  - **Small Globe / Moon:** A handful of connected valleys — tight ~2-hour conquest.
  - **Medium Planet:** Multiple biomes (Alpine Pass, Canyon Gorge, Coastal Seawall, Arctic Tundra) — ~10-hour campaign.
  - **Large Planet:** Vast multi-front frontier megabase — 30–100+ hours.
- **90° Grid Compatibility Notes (For Later):**
  - *Latitude-Band ("Tropic") Globe (like Dyson Sphere Program):* Square 90° grid wraps cleanly around latitude bands with step-down fault lines toward the poles — looks breathtaking on a real 3D globe and directly supports multi-planet supply lines.
  - *Region-Patch Globe (like Mindustry's planetary map):* An orbital globe view where each clickable territory is a crisp 90° orthogonal grid map linked to neighboring territories via border rail/bridge ports (zero grid distortion or pole seams).
  - *Cube-Sphere Grid:* 6 square 90° grid faces stitched into a continuous sphere (pinching only at the 8 cube corners).

---

## 2 · Multi-Planet Supply Network
- Once you conquer Planet 1 (e.g., an iron/coal-rich Alpine-Canyon world), you unlock **Orbital Logistics** (mass drivers / cargo shuttles) to land on **Planet 2** (harsher biome, rarer ores, deadlier enemy archetypes).
- **Planet 1 feeds Planet 2:** Your conquered home factory stays alive as an industrial backbone, shipping refined materials, pre-built machinery, or heavy ordnance off-world to jumpstart and supply new planetary fronts.
