# Quarry miner

[Transparent source](quarry-crusher.png) · [Game sprite](../../assets/sprites/miner.png) · [Style reference](hero-smelter-concept.jpg)

The built-in imagegen tool generated the transparent source using the blast smelter as a reference. The game loads this same sprite for both iron and coal miners.

## Runtime export

From the repository root, trim the transparent padding around this specific source image and leave a two-pixel border for filtering.

```sh
magick design/assets/quarry-crusher.png -crop 1220x1067+18+128 +repage -resize 508x -bordercolor none -border 2 PNG32:assets/sprites/miner.png
```

## Generation prompt

> Design ONE new original isometric game building sprite for FactoryTower. The reference smelter is ONLY a style, material, perspective and base-shape reference. Replace all the machinery with a LOW-PROFILE SURFACE ORE MINER / INDUSTRIAL ROTARY QUARRY CRUSHER. This is a different machine. Square canvas. Isolated complete asset, transparent empty background, no cast shadow outside footprint. Same elevated three-quarter isometric orthographic camera as reference, seeing both faces at equal 30-degree ground slopes, no perspective convergence. Broad squat diamond-shaped square foundation, front corner points straight down. Wide and low. Fills 93 percent width with margin. Central visual focal point: a huge flared open angular steel hopper with thick worn ochre yellow armored lips, showing a few jagged dark silvery iron ore rocks and two intermeshing serrated crusher drums. One large industrial motor and chunky exposed dark steel toothed flywheel on left face with yellow guard; blue-slate cast iron housing, short copper hydraulic lines and bolts. On the lower RIGHT-facing side a low centered open CLEAR OUTPUT CHUTE for crushed iron, sticking just past foundation in direction down-right toward the viewer matching the reference chute. On a thin weathered reinforced concrete plinth with dark steel base frame. Functional heavy industrial quarry installation. Daylight from upper left, strong grounded ambient occlusion and crisp clean premium painterly realistic game art, fine worn paint detail and bevels. Strong, chunky, simple recognizable silhouette readable at 170 pixels. No flame, no chimney, no roof, no drilling tower, no vehicle, no tracks or wheels under it, no signs, no letters, no arrows, no stripes, no surrounding scenery, no extra objects.
