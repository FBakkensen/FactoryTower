# Alpine cliff outcrops

ChatGPT’s built-in image generator created [four cliff groups](../../assets/sprites/alpine_outcrops.png) for FactoryTower. The [quarry terrain](../../assets/sprites/terrain_zone1.jpg), [ledge](../../assets/sprites/cliff.png) and [joining ledge](../../assets/sprites/cliff_join.png) guided the elevated camera angle, upper-left sunlight and weathered rock layers. A final generation pass removed the background.

ImageMagick packed the cutouts at native resolution into four 576 × 576 cells in a 1152 × 1152, 8-bit RGBA PNG. Each cell has at least 27 pixels of transparent padding on every side. The bounds below include all nonzero alpha and use pixel coordinates from the top left of the atlas.

| Cell | Shape | x | y | Width | Height |
| --- | --- | ---: | ---: | ---: | ---: |
| Top left | High shoulder | 34 | 58 | 508 | 459 |
| Top right | Split buttresses | 603 | 55 | 521 | 466 |
| Bottom left | Tilted beds | 47 | 622 | 481 | 483 |
| Bottom right | Ochre prow | 607 | 630 | 514 | 468 |

SHA-256 `dd3df8a904be392276fabe318cce7ad40e35da09240952f344bede5e4d22325b`
