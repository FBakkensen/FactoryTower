"""Refresh the standalone sprite previews using ImageMagick 7."""
import argparse
import base64
from pathlib import Path
import re
import subprocess

root = Path(__file__).resolve().parents[1]
page = root / "design/assets/starter-kit-review.html"
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--check", action="store_true", help="fail on missing or stale previews without writing")
args = parser.parse_args()


def embed(match):
    source = root / "assets/sprites" / match["file"]
    webp = subprocess.check_output([
        "magick", source, "-strip", "-quality", "90", "-define", "webp:method=6", "webp:-"
    ])
    encoded = base64.b64encode(webp).decode("ascii")
    return f'{match["prefix"]} src="data:image/webp;base64,{encoded}"'


html = page.read_text(encoding="utf-8")
sprite = re.compile(r'(?P<prefix><img data-sprite="(?P<file>[a-z0-9_]+\.png)")(?: src="[^"]*")?')
if html.count("<img ") != 8 or len({m["file"] for m in sprite.finditer(html)}) != 8:
    raise SystemExit("Expected eight distinct <img data-sprite=...> previews")
updated = sprite.sub(embed, html)
size = len(updated.encode("utf-8"))
if size >= 490_000:
    raise SystemExit(f"Review page too large for T3 ({size} bytes)")
if args.check:
    if html != updated:
        raise SystemExit("Missing or stale previews. Run python3 scripts/embed_starter_kit.py")
else:
    page.write_text(updated, encoding="utf-8")
print(f"8 embedded sprites, {size} bytes")
