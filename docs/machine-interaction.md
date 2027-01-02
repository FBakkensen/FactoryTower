# Building and inspecting machines

**Agreed design · [D-032](decisions.md#d-032--building-and-inspecting-machines).** See [current controls](../README.md#controls) and [build status](STATUS.md) for what you can play today.

Keep ordinary play simple. Start with what players can see on the ground, at the ports and in the moving cargo. Test what they can infer while building a real line before adding indicators or controls.

## Choose a tool and aim

Start and restart empty-handed. Press **[Q](STATUS.md#copying-with-q)** over a belt, splitter, wall, miner, smelter or press to select its tool. If you already hold that type, or point at empty terrain, **Q** clears your hand. The Core leaves your selection unchanged.

Copy the direction and, for machines, the port lane from any tile of the foundation. The original keeps its position, inventory and work in progress. A new placement starts empty. When recipes and filters become configurable, copy those settings too.

The ground tile under the pointer and the tool in hand determine every action, including **right-click** to remove. A tall machine can never claim a tile behind its foundation. For every building, the visible foundation, occupied tiles, collision, selection and placement must agree.

Outline the exact target subtly. Show the whole footprint for a machine or placement preview. Snap even-sized footprints to the nearest grid intersection and odd-sized ones to the nearest tile centre. The full grid stays optional in **F3**.

If artwork hides any part of the target, preview footprint, drag path or relevant ports, smoothly fade **every** machine in the way to about 25% opacity. Keep outlines, belts, cargo, previews and highlights fully visible. Restore the machines when the obstruction clears. No modifier key is needed.

## Place and turn a machine

In ordinary play, **3** previews a [miner](STATUS.md#miner-placement), **4** a [smelter](STATUS.md#smelter-placement) and **6** an [Ordnance Press](STATUS.md#first-shell). All three occupy **2×2 tiles** around the nearest grid intersection. Green marks resource tiles for a miner and clear tiles for a smelter or press. Pale outlines mark ordinary ground under a miner. Red marks obstructions or conflicting deposits. Never overwrite infrastructure or cargo.

Each physical port occupies one tile along an edge. Its artwork and actual transfer point must coincide. A miner has one output. A smelter or press has one input and one output on opposite edges, aligned for a straight path through the same lane.

In ordinary play, each [recessed steel bay](visual-direction.md#belt-connections) lines up with its transfer lane at the tile edge. A connected belt, turntable or splitter carries the deck into the building at full width. An empty bay stays visible. When previewing a miner beside a moving belt, the arrow shows the connection while ore continues along the existing belt. A new turntable appears only after placement.

**R** turns the preview 90° and **F** mirrors it, moving the miner’s outlet or both processor ports to the other lane. Artwork, ports and preview must agree in all eight orientations.

Turning and mirroring a placed machine with empty hands is planned. Keep the same occupied tiles, stock, progress and power state. Recompute connections immediately.

## Choose miner coverage

Cover one to four tiles of iron or one to four tiles of coal. The rest must be clear, ordinary ground. Reject mixed deposits and highlight the conflicting tiles. Preview the exact rate at full power with room for output. Each covered resource tile contributes a quarter of the [F3 miner rate](../README.md#balance). The miner still draws its full rated power at partial coverage.

**A miner rated at 60 ore/min produces 15–60 ore/min with uninterrupted work**

- 1 iron tile gives 15/min, one ore every 240 ticks.
- 2 iron tiles give 30/min, one every 120 ticks.
- 3 iron tiles give 45/min, one every 80 ticks.
- 4 iron tiles give 60/min, one every 60 ticks.

**At the lowest F3 rate, one coal tile gives 3.75 coal/min**

- Set miner output to 15/min. With full power and a clear outlet, one piece takes 960 ticks (16 seconds). Keep the fractional rate in the preview and [production timing](decisions.md#d-031--exact-rates-and-feedback).

Drive the toothed drums from progress through the mining cycle. Less power or less coverage slows them down. A full output, zero power or a pause stops them. Resume from the same point when work continues.

## Connect a line

Drag belts from anywhere. Position and belt direction determine connections automatically. A machine output can feed a compatible belt from the side. A belt pointing directly against the output cannot receive from it. Never redirect a belt to make a connection.

Show relevant ports during hover, inspection, placement, connection and when seeing through a machine. Holding a belt or splitter near a port also reveals it. Cyan arrows point inward and amber arrows point outward. Hollow arrows mean disconnected and solid arrows mean connected. Show whether a proposed connection is compatible while building.

At a [splitter](STATUS.md#splitter-to-smelter), follow the small cyan arrow from the incoming belt and the amber arrow to an outgoing belt. A smelter touching the splitter uses its own cyan intake arrow on their shared edge. Recompute that arrow for the proposed rotation before placement, even with logistics view off. Cargo continues along the existing route until the player confirms the replacement.

Before the first feed, if the back arm meets a receiver, suggest the free arm opposite it as the inlet. Use the other free arm if that approach is occupied. Show a hollow cyan inlet and a hollow amber exit where the belts are missing. Skip this suggestion beside another splitter.

One incoming belt or machine outlet sets the inlet even when empty. If it occupies a configured exit, use the back arm instead. With multiple feeds or no suggested or fixed inlet, use the configured forward and right exits. A queue never changes these connections. Rotating the preview can leave the same two exits.

**A belt feeding from the west gives three possible exit pairs**

- Facing west or north sends cargo north and east.
- Facing east sends cargo east and south.
- Facing south sends cargo north and south.

Adjacent compatible ports can pass items directly. Respect capacity and backpressure. When there is room, transfer the item at the tick boundary when production completes. The receiver can start work on the next tick regardless of which machine updates first.

## Inspect without interrupting play

With empty hands, **left-click the Core** to inspect [plate stock](STATUS.md#core-ports-and-recovery) while the factory runs. Type a limit, use **−** or **+**, or toggle **Unlimited**. Press **Esc**, click the close button or click the Core again to close the panel. Selecting a tool also closes it.

**[Press inspection · Approved](STATUS.md#first-shell)**

With empty hands, click any press foundation tile. The input count includes the plate in progress. A completed shell counts once even while held at the outlet. Compare the actual average with the rate the machine can sustain with enough plates, power and output space.

**[Smelter inspection · Approved in play](STATUS.md#smelter-inspection)**

With empty hands, **left-click** any tile of a smelter’s foundation. The outline marks the selected furnace. Its live panel replaces the hover reading and stays open while you build.

Check the current status, iron ore, plates held and progress through the current cycle. The full panel shows [this smelter’s average plates per minute](STATUS.md#smelter-inspection) alongside its rated output and power draw. Narrow windows keep the compact readings.

Press **Q** over empty ground to put the tool away. With empty hands, click another smelter, press or the Core to switch panels, or click empty ground to close. **Esc** or the **×** button also closes the panel.

**Planned extensions to machine and belt inspection**

Extend the same controls to other machines and belts. Keep hover readings for quick checks. Highlight the selection and show live production, inventory, power, connections, [throughput and utilization](decisions.md#d-030--read-the-line-by-watching-it) where applicable. Let players change settings in the industrial-style panel on the right and adjust the viewport to keep the factory in view.

Keep the inspected machine solid by default. Draw obscured ports and immediately connected belt segments over it. Aiming at a hidden tile still fades the machine.

## Logistics view

Selecting a belt or splitter opens logistics view across the visible factory. Keep bases, ports, belt directions and moving cargo visible before and throughout a drag, even far from the pointer. Keep the same camera, simulation and interactions. Make blockages and disconnected ports visible. Hover for exact readings. Extend this view as more types of logistics become playable.

Press **L** or click **Logistics** in the dock to toggle the current view. Turning it on manually keeps it on across tool changes. Turning it off while routing suppresses automatic activation until the player leaves both transport tools and selects one again.

For a smelter, show only the dedicated intake and outlet. The other lane stays closed even if a belt faces the same edge.

## Open question · When would a warning help?

Research separately how and when to warn about a disconnected port, a full output or an incompatible feed. First compare these situations in ordinary play with the existing visuals and readings.

**A queue can coexist with full production**

- Feed one 30 plates/min smelter from a 60 iron ore/min miner. Keep the plate belt moving. Iron can queue while the smelter continues making 30 plates/min.

**A missing belt can stop production**

- Remove the route out of the same smelter, leaving no direct receiver. Once the output fills, the smelter cannot continue. Iron can queue here too.

Check whether players can identify what is still working, where flow stops and what to change. Warning behavior remains undecided.
