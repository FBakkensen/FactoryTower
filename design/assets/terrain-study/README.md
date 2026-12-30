# Quarry cliff study

One 2 × 2 outcrop for visual review. ChatGPT's built-in image generator used the [terrain plate](../../../assets/sprites/terrain_zone1.jpg) as the geology and lighting reference. The [opening quarry](../../renders/quarry.png) was the gameplay-scale comparison. The second pass revised the first output with the same plate. Only the revised source is kept here.

## In-engine study

These renders come from a temporary scene only. Compare the [opening view at 0.99×](gameplay.png) with the [detail at 1.86×](detail.png). The [build grid](alignment.png) marks the eight blocked cells (`x=13..16`, `y=4..5`) in amber and neighboring ground in cyan.

The scene draws the 2 × 2 sprite at (14, 5) and (16, 5). Between those draws, it uses a mirrored copy as a temporary connector, centered at (15.2, 5) and shifted two world pixels left and two down. The mirror reverses the lighting and repeats distinctive rock details. Production needs a dedicated connector.

## Placement

Draw the 600 × 520 RGBA export at 224 × 194 world pixels. Start with the center of the 224 × 120 ground diamond at (112, 134) from the sprite's upper left, or approximately (300, 359) in export pixels. The frontmost rock sits a little left of the diamond tip. Test overlap at scene scale. The irregular rim and projecting right shelf are visible landmarks when repeated. This is a cutout without a ground shadow or guaranteed seamless joins.

## Export

The 1362 × 1155 source has faint alpha specks beyond the silhouette. This crop leaves about six source pixels of padding around the 5% alpha bounds. It preserves the generated alpha within the crop.

```sh
magick cliff-source.png -crop 1276x1106+43+29 +repage -resize 600x PNG32:cliff.png
```

## Initial prompt

Create one original transparent isometric game sprite by reworking the exposed alpine escarpment in the upper left of the supplied terrain plate into a standalone natural rock ledge. Use the plate as the reference for geology, colors, lighting, surface detail scale and near-photorealistic painterly rendering. Remove the entire surrounding scene. Show only ONE outcrop, fully visible with clear transparent padding on every side, centered on a square RGBA canvas.

Orthographic game camera looking down about 30 degrees. This is a broad raised rocky step on a 2 by 2 isometric grid. The wide, mostly level top recedes to a loose rear point and projects toward us at center front. Roughly diamond-shaped top with 2:1 width to depth, front edges trending 30 degrees down-left and down-right, both cliff faces clearly visible. For proportions, at 224 pixels wide the top spans about 115 pixels vertically and the vertical rock rise adds another 75 pixels, for about 190 pixels overall height. Give the rim irregular broken projections and deep offsets. It must feel like a natural alpine cliff, asymmetric and eroded.

Match the reference's dusty mossy brown soil on the sunlit top with tiny tufts of dry olive alpine grass, a few scattered pebbles and exposed flat stone along the broken lip. Below it, chunky vertically fractured cliff buttresses with irregular horizontal strata of weathered taupe, muted burnt ochre and cool slate. Upper-left sunlight picks out warm weathered bevels, dark occlusion in fissures, shaded right face. Keep the masses large enough to read at gameplay size. Let a few pieces of loose scree nestle against the rugged foot where it meets ground level. End the sprite there. No cutaway soil, no geometric cut base, cube or floating island. No surrounding ground patch, detached cast shadow, horizon, landscape, trees, water, buildings, text, outlines or grid. All empty space genuinely transparent.

## Revision prompt

Revise the single transparent rock ledge in image 1, using the natural cliff in the upper left of image 2 as a geology reference. Keep image 1's exact isometric camera, broad flat mossy soil top with fine grass and pebbles, warm taupe left and slate right coloration, upper-left lighting and realistic fine detail. Change only the shape of the cliff: raise the vertical rock faces by about 45 percent so the overall silhouette is approximately 224 wide by 190 high, and break up the too-regular block outline. Set one large section of the left rim deeply back into a notch and project one chunky irregular crag out of the right face. Make the stepped and fractured natural stone buttresses unequal in width and more varied in profile, preserving the roughly diamond footprint and two diagonals. No rigid straight geometric edge runs. Keep just a few small scree rocks tucked right against the base. Show a single complete outcrop, fully visible, centered with generous completely transparent margins. No cast shadow, ground patch, scene, trees, water, sky, buildings, text or grid. Genuine RGBA transparency.
