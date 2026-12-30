# Quarry conveyor junctions

Both transparent sources were generated with ChatGPT’s built-in image generation using [belt-opt1-apron.jpg](belt-opt1-apron.jpg) as the reference. The [starter kit](starter-kit-review.html) shows the runtime sprites beside the straight apron. In the running game at normal zoom, check deck height and cargo visibility at the belt connections before making any edits.

Run the ImageMagick commands from the repository root. The crops fit these exact sources and leave two transparent pixels around each straight-alpha RGBA PNG for filtering.

## 90° belt turn

[Transparent source](quarry-turn.png) · [Game sprite](../../assets/sprites/belt_turn.png)

### Generation prompt

> One original game sprite on a transparent background. Match the reference outdoor quarry belt in material, wear and lighting ONLY. Create a different piece of the same machinery, a compact SQUARE FLAT STEEL TRANSFER TABLE to connect conveyors. Exact orthographic isometric camera, seeing equal left and right sides, looking down 32 degrees. Perfect square horizontal top appears as a SYMMETRICAL DIAMOND with one corner pointing straight at viewer, long horizontal diagonal twice the short vertical diagonal. Entire machine is very low profile, height of base from floor to deck only 20 percent of width. All four edges completely open for ore cargo to roll in or out, absolutely no raised walls, no fences. The top has a large perfectly flush circular steel turntable inset into the square deck, made of parallel slats of worn dark overlapping steel apron pans, with a slim bright worn metallic rim and bolts around it. Small ochre clamps at the four tips. Recessed charcoal channel steel frame, a few rugged supports with dark narrow feet. Industrial realism, crisp highlights from top left, detailed materials but strong simple shapes at small size. No symbols or stripes, no labels, no cargo, no external shadows, no environment, no connecting belt extensions. Entire single asset centered, margin around all edges.

### Runtime export

```sh
magick design/assets/quarry-turn.png -crop 1221x811+276+48 +repage -resize 380x -bordercolor none -border 2 PNG32:assets/sprites/belt_turn.png
```

## Dual splitter

[Transparent source](quarry-splitter.png) · [Game sprite](../../assets/sprites/splitter.png)

### Generation prompt

> One original game sprite on a transparent background. Match the reference outdoor quarry belt in material, wear and lighting ONLY. Create a different piece of the same machinery, a compact SQUARE FLAT STEEL TRANSFER TABLE to connect conveyors. Exact orthographic isometric camera, seeing equal left and right sides, looking down 32 degrees. Perfect square horizontal top appears as a SYMMETRICAL DIAMOND with one corner pointing straight at viewer, long horizontal diagonal twice the short vertical diagonal. Entire machine is very low profile, height of base from floor to deck only 20 percent of width. All four edges completely open for ore cargo to roll in or out, absolutely no raised walls, no fences. It is a DUAL SPLITTER machine. Distinct from a corner conveyor because of its bold weathered ochre yellow armored outer frame surrounding a recessed dark steel slat deck. A single prominent broad raised brass golden Y-shaped diverter set flush into the dark gunmetal top deck: one stem entering from top left screen, branching to the two near sides, lower right and lower left. Flat open junction, no arrows. Very simple bold and readable against dark metal. Both side faces are mechanical with horizontal steel rails, recessed dark wheels, visible drive and riveted ochre yellow support columns on short feet. Industrial realism and crisp bright bevels, sun from top left. No labels or numbers, no stripes, no cargo, no external shadows, no environment, no connecting belt extensions. Entire single asset centered, margin around all edges.

### Runtime export

```sh
magick design/assets/quarry-splitter.png -crop 1404x855+185+26 +repage -resize 380x -bordercolor none -border 2 PNG32:assets/sprites/splitter.png
```
