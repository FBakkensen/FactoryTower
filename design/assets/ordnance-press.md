# Ordnance Press and shell

ChatGPT’s built-in image generation produced the original transparent [press](ordnance-press.png) and [shell](shell.png). The press edit started from the [inner smelter](../../assets/sprites/smelter_inner.png). The [approved furnace](hero-smelter-concept.jpg), [two-smelter study](../renders/compare-B-25d-sprites.png) and [quarry miner](quarry-crusher.md) guided the scale and lighting check.

## Runtime sprites

Use the smelter’s 2×2 footprint, opposite belt ports and bottom anchor. The [inner press](../../assets/sprites/press_inner.png) opens near the front corner. The [outer press](../../assets/sprites/press_outer.png) opens under the motor. The visible port discharges to the east or south and takes plates from the westbound or northbound belt. Flip the artwork horizontally for north and south. Mirroring the layout swaps the lane. The far port stays hidden.

The export keeps the same ram and motor in both views. The mask selects the approved [steel bays](shared-ports.md), including the copper elbow, threshold and foot of the plinth, from the matching smelter sprites. The renderer supplies the moving apron and ground shadow.

Draw one upright [shell](../../assets/sprites/shell.png) per item. At 24×32 world units, center it 10 units above the cargo position to seat the brass rim on the apron. The red nose separates it from hot plates and the upright gold casing distinguishes it from ore. At three items per tile, adjacent centers on a straight belt differ by 56/3 units horizontally and 10 vertically.

## Export

From the repository root with Bash and ImageMagick 7, export straight-alpha RGBA PNGs. The press position uses the full source canvas. The shell crop excludes stray near-transparent pixels before scaling.

```bash
set -eu
for lane in inner outer; do
    magick design/assets/ordnance-press.png -resize '512x482!' \
        "assets/sprites/smelter_${lane}.png" \
        \( -size 512x482 xc:black -fill white -draw \
           'polygon 226,339 248,345 267,345 336,311 338,299 337,294 340,291 345,292 351,296 354,304 483,239 511,239 511,481 0,481 0,333 23,327 110,371 196,421 221,433 226,430' \
           -blur 0x0.8 \) \
        -channel RGBA -fx 'u*(1-u[2].r)+v*u[2].r' +channel \
        -depth 8 -strip "PNG32:assets/sprites/press_${lane}.png"
done
magick design/assets/shell.png -crop 620x1206+250+129 +repage -resize x114 \
    -gravity center -background none -extent 96x128 -strip PNG32:assets/sprites/shell.png
```

## Exact prompts

### Press

With the inner smelter as the only input image and transparency enabled.

> Use case: precise-object-edit. Edit the attached transparent isometric game sprite. Convert this furnace into ONE new, unmistakable industrial HYDRAULIC STAMPING PRESS on the identical square raised platform. Preserve the existing diamond concrete plinth, lower steel right wall with single empty dark loading bay, right railing, steel corner pillars, camera, scale and angle EXACTLY. Remove BOTH chimneys, the oven, flame, grating and rounded furnace body completely. In their place: a very bold squat inverted U-shaped portal frame facing down-left, broad heavy rectangular chipped ochre yellow crosshead with chamfered corners, dark bolted steel ends and a short wide raised round hydraulic boss centered on top, supported on two massive steel uprights. The OPEN front has a large bright polished silver vertical ram descending from the crosshead, a chunky worn yellow horizontal pressing shoe suspended above a clear dark gap and a flat silver anvil, all highly visible from the left. A compact slate blue motor pack and a couple of copper pipes on the right, behind the existing railing. The open ram is the hero. Industrial realism. Same precise detailed hand-finished AAA 3D game sprite, daylight from upper left, restrained wear, steel framing. Strong graphic silhouette readable at small scale. Elevated orthographic isometric view exactly matching original. Whole object fully visible including base, centered on true transparent alpha with a small clear margin. No words, no logo, no stripes, no belts, no cargo, no fire, no stacks, no smoke, no scenery or shadow outside plinth.

### Shell

Generated with transparency enabled and no input images.

> Use case: stylized-concept. A single tiny 2.5D cargo game sprite of ONE fictional industrial autocannon shell, upright, resting flat on its base. Short and very stocky chunky shape, height just 1.65 times its width. Bold continuous silhouette. Seen from isometric elevated 28 degrees above horizontal, orthographic, slightly see top. Bright glossy scarlet red painted ogive nose smoothly tapers to a rounded point, occupying upper 40 percent of entire silhouette. One very narrow polished silver steel collar separating the red nose from a wide simple golden brass cylindrical casing. Wide raised gleaming brass footing with a single dark annular groove around the bottom. Crisp light glint on left, rich deep brown shading on right. Like a premium realistic pre-rendered game pickup, strong legibility at just 13 pixels wide. Sunlight from upper left. Plain clean smooth industrial surfaces and restrained bevels. Large centered isolated object with empty transparent background and small margins. No cast shadow outside object or ground, no scenery, no extra objects, no people, no smoke, no flames, no gears, no marks, text, letters or symbols.
