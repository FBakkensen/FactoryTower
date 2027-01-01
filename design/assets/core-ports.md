# Central Core belt ports

The compact quarry keeps the original six-bay Core. Ordinary play uses a [fitted copy](../../assets/sprites/core_bays.png) so the piers line up with the three belt lanes on each face. The original sprite supplied the visual reference for the [miner and smelter walls](shared-ports.md).

ChatGPT’s built-in image generation edited the original 512×489 `assets/sprites/core.png` from commit `5ae85629b153f6356b4beb9df7c84b124dfaa431`. The [approved smelter](hero-smelter-concept.jpg) and [two-smelter study](../renders/compare-B-25d-sprites.png) supplied lighting and material references. Each visible wall has one opening for each of the three tiles. The two rear walls are hidden by the tower.

## Runtime export

Resize the [transparent source](core-ports.png) to the original [runtime canvas](../../assets/sprites/core.png), preserving straight alpha.

```sh
magick design/assets/core-ports.png -resize '512x489!' -strip PNG32:assets/sprites/core.png
```

## Align the walls and belt ends

The [offline exporter](export-docks.c) resamples the two lower walls to match lane spacing, preserving the top of the tower. It also samples the existing [steel apron](../../assets/sprites/belt_apron.png) one support interval farther along the deck. The [end sprite](../../assets/sprites/belt_end.png) continues the plate and rail under the catwalk with a baked contact shadow. Its 72 extra rows above the belt leave the original placement origin at (0, 72). All three machines share this end.

Run from the repository root with a C compiler and libpng. The game loads the two resulting textures directly.

```sh
(
    set -eu
    scratch=$(mktemp -d)
    trap 'rm -rf "$scratch"' EXIT
    cc -ffp-contract=off design/assets/export-docks.c -lpng -lm -o "$scratch/export-docks"
    (cd assets/sprites && "$scratch/export-docks")
)
```

## Edit prompts

The second pass used the output of the first pass as its sole input. It widened the sockets and reduced the gap at the front corner.

### First pass

> Precise object edit. Image 1 is the sole edit target, our transparent 512x489 isometric Central Core. Images 2 and 3 are material and lighting references ONLY. Return one identical isolated cyan reactor sprite in the same framing on genuine transparent alpha. Surgical change only to the two visible lower walls below the catwalk railing. On EACH of the two lower walls replace the single long chute and its flanking maintenance panels with a row of THREE evenly spaced matching dark, open belt sockets with short steel lips. Six sockets visible in total, three projecting towards bottom-left and three towards bottom-right. Each socket is a large recessed black rectangular tunnel with a beveled thick weathered iron surround and very short steel tray with raised edges ending FLUSH with the outer bevel of the foundation. Spread the sockets across the full width of each wall, one at the center of each third. Looking from left to right, tray lip centers on the reference canvas should be (48,352), (130,393), (213,434), (299,434), (382,393), (464,352). Keep narrow bolted vertical supports between sockets. No long protruding slides. Keep the entire upper structure unchanged including exact bright cyan coil reactor, antenna, copper pipes, mustard yellow panels, handrails, sunlight and shadows. Preserve square isometric concrete plinth with straight diagonal edges, camera angle, hue, high-detail realistic hand-painted 3D rendering, full silhouette and scale. No labels, icons, arrows, belts, text, ore, ground or cast shadow outside sprite. No clipping.

### Second pass

> Precise object edit. Keep this exact transparent game sprite of a reactor tower, but correct ONLY the placement and width of its six lower conveyor openings. They MUST extend all the way out to the edge of the concrete foundation. Widen all six black openings and their metal surrounds. Extend each lower steel tray out from its mouth to cut through the concrete rim to make the lower lip flush with the outer edge of the foundation. The entrances need to fill the whole length of each wall. Move the two innermost entrances towards each other to meet right at the front corner by removing the entire fat front corner post between them and replacing it with a very slim steel beam. Move the outermost entrances toward the ends of the foundation, narrowing the outermost corner supports. Leave equal spacing between all three openings on each face. Still EXACTLY THREE dark rectangular belt sockets per face, SIX IN TOTAL. Two rows of three. No additional sockets, no long overhanging ramps. Preserve the entire upper structure and original diamond footprint, same scale, camera angle, lighting, texture and framing. Same detailed weathered metal. Preserve open negative space on genuine transparent alpha. No floor, shadow outside sprite, labels, icons, arrows or belts. No clipping.
