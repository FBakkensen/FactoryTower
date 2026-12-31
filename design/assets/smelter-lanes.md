# Smelter lanes

ChatGPT’s built-in image generation edited the [original quarry smelter](../../assets/sprites/smelter.png) twice. Each 2×2 smelter has one painted opening on the visible pipe wall. The other port is on the far wall. Changing lanes selects the other sprite. The renderer flips the sprites horizontally when the pipe wall faces left. The original sprite remains in use for the compact quarry.

- [Inner lane source](smelter-inner.png) · [Runtime sprite](../../assets/sprites/smelter_inner.png) · The chute is beside the corner nearest the camera.
- [Outer lane source](smelter-outer.png) · [Runtime sprite](../../assets/sprites/smelter_outer.png) · The chute is under the horizontal tank.

## Runtime export

From the repository root, resize each transparent 1293×1217 source to the same canvas as the original. Preserve straight alpha for the game’s texture loader.

```sh
magick design/assets/smelter-inner.png -resize '512x482!' -strip PNG32:assets/sprites/smelter_inner.png
magick design/assets/smelter-outer.png -resize '512x482!' -strip PNG32:assets/sprites/smelter_outer.png
```

## Edit prompts

Use the following prompt once for each lane, substituting the corresponding paragraph for `{where}`. Coordinates describe the intended belt intersection on the reference canvas.

> Use case: precise-object-edit. Edit target is the attached 512 by 482 transparent isometric game sprite. This is a surgical local change to the LOWER RIGHT WALL ONLY. Keep the existing industrial furnace, framing, original near-square aspect ratio, exact lighting, alpha silhouette, scale and orientation. Preserve both smokestacks, pipes, vents, rivets, brass yellow paint, hot glowing barred door on left, railings, square foundation and the entire top 55% identically. Change ONLY the position of the little steel delivery chute on the diagonal right-facing bottom wall. Remove the existing center socket and its slide entirely and seamlessly replace that area with matching solid bolted black iron plates and unbroken foundation. Reinstall that one rectangular dark mouth with short silver steel slide and raised steel sides, running outwards toward lower right parallel to original, ONLY at the following position: {where}. Mouth must be recessed at belt level with its integrated shallow chute terminating flush with the bevel edge of the stone foundation. This is ONE chute only. Preserve the straight diagonal edges of the diamond base. No more than one opening on the pipe wall. No other design changes, extra chutes, adapters, arrows, icons, stripes, decals, text, ore, belts or shadows outside object. Original high detail painted 3D game asset. Full sprite isolated on genuine transparent alpha without cropping or extra space.

### Inner lane

> INNER LANE. Move the entire outlet LEFT AND DOWN along the same wall by one quarter of that wall's width, from the middle directly into the LEFTMOST panel immediately beside the front-most corner pillar under the small railing, close to the left-hand fire door. All the right half of the pipe wall should now be sealed iron panels. The slide's outer lip must be centered at source coordinate (320,429), 62.5% across and 89% down. Its wall opening should be at (295,397)

### Outer lane

> OUTER LANE. Move the entire outlet RIGHT AND UP along the same wall by one quarter of that wall's width, from the middle directly into the RIGHTMOST panel by the far right corner pillar just under the big cylindrical silver horizontal tank and its brass valve. All the left half of this pipe wall should now be sealed solid iron panels. The slide's lip must be centered at source coordinate (447,361), 87.3% across and 75% down the image. Its wall opening should be at (420,326)
