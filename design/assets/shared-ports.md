# Recessed steel belt openings

The [Core](core-ports.md) has three open bays along each visible face. On the [miner](miner-lanes.md) and [smelter](smelter-lanes.md), one bay opens under the catwalk on the side facing the belt. The steel floor, posts and dark interior belong to the wall. The [renderer](../../app/engine.blood) supplies the moving belt.

ChatGPT’s built-in image generation produced two complete walls using the [Core sprite](../../assets/sprites/core.png) as the second reference. Each wall has two possible openings. The export takes one bay at a time from the new wall, including the supporting pier and the threshold. It preserves the other half of the closed wall and the original upper machinery so that moving parts stay in place when lanes change.

- The [miner wall](miner-bays.png) started from the [rear view](../../assets/sprites/miner_rear.png).
- The [smelter wall](smelter-bays.png) started from the [closed smelter](smelter-closed.png) resized to 512×482. The closed version came from the [earlier inner chute](smelter-inner.png) at the same size.

## Runtime export

Run this block from the repository root with Bash and ImageMagick. The polygons select pieces of the generated sprites in canvas pixels. The inner crop scales along the wall to center the belt between the posts. The alpha mask softens the cut by a fraction of a pixel.

```bash
(
    set -eu
    scratch=$(mktemp -d)
    trap 'rm -rf "$scratch"' EXIT
    magick design/assets/smelter-closed.png -resize '512x482!' -strip "PNG32:$scratch/smelter.png"
    magick design/assets/miner-rear.png -resize '512x448!' -strip "PNG32:$scratch/miner.png"
    magick design/assets/smelter-bays.png -resize '512x482!' "$scratch/smelter-bays.png"
    magick design/assets/miner-bays.png -resize '512x448!' "$scratch/miner-bays.png"
    export_machine_bay() {
        local machine=$1 lane=$2 polygon=$3
        local fit=()
        if [[ $lane == inner ]]; then
            fit=(-distort AffineProjection "0.83,0.0765,0,1,41,-18.45")
        fi
        magick "$scratch/$machine.png" \
            \( "$scratch/$machine-bays.png" "${fit[@]}" \
                \( +clone -alpha off -fill black -colorize 100 -fill white -draw "polygon $polygon" -blur 0x0.65 -alpha copy \) \
                -compose DstIn -composite \) \
            -compose Over -composite -depth 8 -strip "PNG32:assets/sprites/${machine}_$lane.png"
    }
    export_machine_bay smelter inner '243,351 272,351 330,324 353,317 353,383 359,397 347,406 280,439 243,439'
    export_machine_bay smelter outer '362,311 466,256 475,268 475,324 480,336 368,395 363,393'
    export_machine_bay miner inner '228,333 254,333 354,295 355,371 246,413 223,404'
    export_machine_bay miner outer '367,288 494,239 494,309 369,365'
)
```

## Edit prompts

For the two walls use `yellow smelter` or `yellow ore crusher` in place of `{machine}`.

> Precise-object-edit. Image 1 is the target existing transparent isometric game sprite of a {machine}. Image 2 is ONLY a material and dock construction reference, a different building with recessed loading tunnels. Return IMAGE 1 at the same camera and aspect ratio, changing ONLY the entire brown steel lower right side wall below the catwalk railing. Remove all its existing solid plates and buttresses, cut away the wall entirely there and make EXACTLY TWO equally wide spacious open loading tunnels on that right-facing side ONLY, spanning the full length end to end underneath the metal catwalk: a single narrow structural steel pier in the exact middle, and a slender pier on either end at each corner. No divider inside either bay. Like the reference, the existing deck itself serves as a continuous lintel over the broad shadowed voids. The deep interior of each bay disappears to rich charcoal-black, lit bevels, thick vertical inner jambs and heavy scuffed steel landing plates lying flush atop the existing concrete plinth recede back into soft shadow. Genuine structural depth and occlusion, no bolt-on trim, no doors, no shutters, no lights, no protruding belt or ramp, no cargo. Leave left wall, foundation outline and upper machinery completely unchanged. Same near-photorealistic detailed game render, same lighting, color and scale. Preserve full silhouette, separate on transparent background.

The prompt for the closed smelter used only the earlier inner chute as input.

> Precise object edit. Keep the attached 512x482 transparent game sprite EXACTLY unchanged except the little chute and mouth on the lower right wall. Remove that one chute entirely, including the raised side rails, slide and dark opening itself, and seamlessly replace it with a flush unbroken plate of matching bolted dark steel on a straight continuous concrete foundation. The right wall below the railing must be closed across its full width with no doors, pipes, vents or transfer openings. Do not change any other part. Preserve exact framing, scale and silhouette, upper chimneys, furnace, railing, pipes, bright orange glowing fire door on left, ochre yellow and steel details, rivets, lighting, 3D style, exact orientation, shadows within the sprite and transparent backdrop. Full sprite isolated on genuine transparent alpha. No cropping, added space, labels, shadows outside object or text.
