# Quarry river textures

ChatGPT’s built-in image generator produced these two original 1254×1254 PNGs from text. The [opening quarry](../../renders/quarry.png) and [two-smelter study](../../renders/compare-B-25d-sprites.png) guided the palette. Each texture covers about six world tiles per side.

## [Water](water.png) · [Game texture](../../../assets/sprites/river_water.png)

> Square seamless tiling game terrain texture. Entire image is ONLY the moving surface of a clear turquoise alpine river seen straight down from overhead at 90°, covering about 16 by 16 metres. Crisp grounded naturalistic detail of a high-end prerendered strategy game. Rich dark petrol teal depths, patches of luminous mineral turquoise, sunlit aquamarine ripples, fine broken filaments of icy white bubbles and glints in small irregular groups. The current runs top to bottom, winding slightly and making subtle braids and eddies. Mostly tranquil color with a few lively broken foamy ripples across soft turbulence. Balanced contrast and scale, restrained natural colors in warm alpine daylight. Make a seamless tileable diffuse map repeating on BOTH axes with matching opposite edges. Continuous water across every edge, no focal point, no banks or rocks, no land or bottom visible, no sky or clouds, no boats, no labels, no border, no grid, no vignette.

## [Gravel](gravel.png) · [Game texture](../../../assets/sprites/river_gravel.png)

> Square seamless tiling game terrain texture. Entire image is ONLY a sunlit gravel riverbed seen straight down from overhead at 90°, covering about 16 by 16 metres. Crisp grounded naturalistic detail of a high-end prerendered strategy game. Dominant pale sandy ochre fine grit with naturally scattered irregular groups of smaller pebbles and weathered tumbled fractured cobbles, warm beige sandstone and cool slate grays with a few iron red stones. Natural varied density, many tiny chips, patches of packed grit and occasional larger stones (largest 3 to 5 percent of image width), short contact shadows, dry matte mineral surfaces. Warm light from upper left. Make a seamless tileable diffuse map repeating on BOTH axes with matching opposite edges. Even overall tone across all edges. No large boulders, no water, no banks, no grass, no plants, no sky, no path or tire tracks, no labels, no border, no grid, no vignette.

## Export

Run ImageMagick from the repository root. The one-pixel offset centers the source join within a sample. The Lanczos filter wraps across both edges.

```sh
for asset in water gravel; do
  magick design/assets/river/$asset.png -roll +1+1 -virtual-pixel tile -filter Lanczos -distort Resize 512x512 +repage -strip PNG24:assets/sprites/river_$asset.png
done
```
