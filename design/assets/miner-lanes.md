# Quarry miner lanes

Ordinary play uses the [inner bay](../../assets/sprites/miner_inner.png) by the front corner or the [outer bay](../../assets/sprites/miner_outer.png) under the far hydraulic piston. Both come from the [same two-bay wall](miner-bays.png). The [export instructions and prompts](shared-ports.md) preserve the hopper, flywheel and exposed teeth across lane changes. The compact quarry keeps its [original miner](../../assets/sprites/miner.png).

The [rear view](../../assets/sprites/miner_rear.png) shows two closed walls when the outlet faces away. It also supplies the machine body for both visible lanes. Resize the [transparent source](miner-rear.png) from the repository root to reproduce it.

```sh
magick design/assets/miner-rear.png -resize '512x448!' -strip PNG32:assets/sprites/miner_rear.png
```

## Rear view and earlier chute prompts

ChatGPT’s built-in image generation edited the original miner to produce the rear view and two earlier studies with protruding chutes, [inner](miner-inner.png) and [outer](miner-outer.png).

Use the original miner as input and replace `{where}` with the instructions for that variant. Coordinates refer to the game sprite.

> Use case: precise-object-edit. Surgical edit of attached 512 by 448 transparent isometric game sprite. Keep entire existing industrial quarry crusher, original framing and aspect ratio, scale and orientation, lighting and silhouette, upper 58% IDENTICAL including all hopper rocks, yellow ochre armor, visible toothed crusher drums, drive motor and flywheel, railings and pipes. Only edit the LOWER RIGHT WALL below the railing. Remove existing large central ore chute, its pebbles, mouth and slide entirely. Seamlessly replace this area with solid matching bolted dark iron plates and unbroken foundation, straight edges of diamond-shaped concrete base. {where} No further changes, no extra chutes, adapters, arrows, icons, stripes, decals, text, ore outside hopper, conveyors, or shadows outside object. Preserve original high detail painted 3D game asset. Full sprite isolated on genuine transparent alpha without cropping or extra space.

### Inner lane

> Reinstall a single scaled-down small rectangular opening in the LEFTMOST steel panel of this right wall immediately beside the front-most corner pillar under the small railing by the flywheel. Move it WAY LEFT AND DOWN from the old center position. All middle and right panels sealed. The new mouth must be at belt level at (294,364) leading into a short shallow empty silver steel slide with raised steel sides running toward the lower right ending flush with the beveled foundation edge. Its outer lip center at (320,395), 62.5% across and 88% down the reference canvas.

### Outer lane

> Reinstall a single scaled-down small rectangular opening in the RIGHTMOST steel panel of this right wall at the far right corner pillar under the small railing by the far right hydraulic piston. Move it WAY RIGHT AND UP from the old center position. All middle and left panels sealed. The new mouth must be at belt level at (420,296) leading into a short shallow empty silver steel slide with raised steel sides running toward the lower right ending flush with the beveled foundation edge. Its outer lip center at (447,327), 87.3% across and 73% down the reference canvas.

The first pass put the chute too near the far corner. Resize that result to the original canvas and use it as input to a second edit.

> Surgical edit to the lower right wall of the attached transparent 512 by 448 game sprite ONLY. Preserve every detail of this machine's upper 58 percent including rocks, teeth, gears, ochre hopper, pistons, preserve the concrete plinth and entire left face identically. Change only the placement of the single small steel outlet below the railing. Move the entire outlet LEFT and DOWN along the same wall by just one half of a panel, ON TOP OF the last pillar, straddling two panels. Place it directly below the right hydraulic cylinder, precisely between the last two panels, 3/4 of the distance along the wall from left to right. The chute replaces the dividing pillar. Preserve the same angle of the steel slide pointing out down-right. Outer lip should now be centered at (447,327), 87% across and 73% down. Its wall mouth should be at (412,298), directly beneath the hydraulic piston above. Keep the slide empty brushed metal and recessed at belt level ending flush with the beveled concrete edge. Exactly one opening. No other changes, no ore outside hopper, no additional parts, text, icons, conveyor or shadow. Full original painted sprite fills canvas at same orientation, framing, lighting, transparent background.

### Rear outlet

> The entire wall below the railing must now be solid uninterrupted steel armor panels, with a continuous narrow concrete foundation visible below. NO chute or opening anywhere.
