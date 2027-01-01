# Smelter lanes

Ordinary play uses the [inner bay](../../assets/sprites/smelter_inner.png) near the front corner or the [outer bay](../../assets/sprites/smelter_outer.png) under the tank. The opposite port is on the far wall. Both views use the [same two-bay wall](smelter-bays.png) and the [same furnace body](smelter-closed.png). See the [export instructions and prompts](shared-ports.md). The renderer flips the sprites horizontally when the pipe wall faces left. The compact quarry keeps its [original smelter](../../assets/sprites/smelter.png).

## Earlier chute prompts

ChatGPT’s built-in image generation edited the original smelter to produce the [inner chute](smelter-inner.png) and [outer chute](smelter-outer.png). The inner chute supplied the starting point for the closed smelter. Reproduce that input at game resolution from the repository root.

```sh
magick design/assets/smelter-inner.png -resize '512x482!' -strip PNG32:smelter-chute-reference.png
```

Use the following prompt once for each lane, substituting the corresponding paragraph for `{where}`. Coordinates describe the intended belt intersection on the reference canvas.

> Use case: precise-object-edit. Edit target is the attached 512 by 482 transparent isometric game sprite. This is a surgical local change to the LOWER RIGHT WALL ONLY. Keep the existing industrial furnace, framing, original near-square aspect ratio, exact lighting, alpha silhouette, scale and orientation. Preserve both smokestacks, pipes, vents, rivets, brass yellow paint, hot glowing barred door on left, railings, square foundation and the entire top 55% identically. Change ONLY the position of the little steel delivery chute on the diagonal right-facing bottom wall. Remove the existing center socket and its slide entirely and seamlessly replace that area with matching solid bolted black iron plates and unbroken foundation. Reinstall that one rectangular dark mouth with short silver steel slide and raised steel sides, running outwards toward lower right parallel to original, ONLY at the following position: {where}. Mouth must be recessed at belt level with its integrated shallow chute terminating flush with the bevel edge of the stone foundation. This is ONE chute only. Preserve the straight diagonal edges of the diamond base. No more than one opening on the pipe wall. No other design changes, extra chutes, adapters, arrows, icons, stripes, decals, text, ore, belts or shadows outside object. Original high detail painted 3D game asset. Full sprite isolated on genuine transparent alpha without cropping or extra space.

### Inner lane

> INNER LANE. Move the entire outlet LEFT AND DOWN along the same wall by one quarter of that wall's width, from the middle directly into the LEFTMOST panel immediately beside the front-most corner pillar under the small railing, close to the left-hand fire door. All the right half of the pipe wall should now be sealed iron panels. The slide's outer lip must be centered at source coordinate (320,429), 62.5% across and 89% down. Its wall opening should be at (295,397)

### Outer lane

> OUTER LANE. Move the entire outlet RIGHT AND UP along the same wall by one quarter of that wall's width, from the middle directly into the RIGHTMOST panel by the far right corner pillar just under the big cylindrical silver horizontal tank and its brass valve. All the left half of this pipe wall should now be sealed solid iron panels. The slide's lip must be centered at source coordinate (447,361), 87.3% across and 75% down the image. Its wall opening should be at (420,326)
