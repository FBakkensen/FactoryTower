# Quarry ledge connector

The [connector](../../../assets/sprites/cliff_join.png) replaces the mirrored middle draw in the [4 × 2 study](README.md). Use it facing the same way as the two ends. At gameplay scale, the exposed left third shows a sunlit band of ochre rock and two low shelves. The front end hides most of the diagonal fracture.

## Art brief

ChatGPT’s built-in image generator reworked [the approved outcrop](cliff.png) with [the terrain plate](../../../assets/sprites/terrain_zone1.jpg) as a geology and color reference. The [detail view](detail.png), [smelter](../hero-smelter-concept.jpg) and [two-smelter scene](../../renders/compare-B-25d-sprites.png) guided the visual comparison.

> Keep the 2 × 2 isometric diamond, camera, height and mossy soil top. Light the front-left face from upper left and shade the slate right face. Give the left buttress tilted, broken taupe and burnt ochre strata, a diagonal cleft and two uneven low shelves. Vary the grass, pebbles and scree, split the front pillars and recess the right shelf. Isolate one complete outcrop on transparency without a ground patch, cast shadow or detached props.

## Export and placement

From this directory, pad the [1363 × 1154 RGBA source](cliff-join-source.png) by three transparent pixels on every side and fit it to the ends’ canvas. This stretches the height by about 2.3% relative to the width. The generated alpha stays intact through resampling.

```sh
magick cliff-join-source.png -bordercolor none -border 3 -resize '600x520!' PNG32:../../../assets/sprites/cliff_join.png
```

Draw at 224 × 194 world pixels. The center of the 224 × 120 ground diamond is (112, 134) from the upper left, approximately (300, 359) in export pixels. The overlap check used the study’s middle position (15.2, 5) shifted two world pixels left and two down, between the draws at (14, 5) and (16, 5). This cutout is designed for that overlap. The irregular rim and scree do not define a seamless tile or a collision boundary.
