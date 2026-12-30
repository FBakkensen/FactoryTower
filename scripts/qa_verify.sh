#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="${1:-design/qa}"
BIN="$REPO_ROOT/factorytower"
FFMPEG="/usr/bin/ffmpeg"

cd "$REPO_ROOT"

echo "=== [1/6] blood check ==="
blood check

echo "=== [2/6] blood lint ==="
blood lint

echo "=== [3/6] blood test ==="
blood test

echo "=== [4/6] blood build --dev app.main ==="
blood build --dev app.main -o "$BIN"

echo "=== [5/6] Run headless QA suite -> $OUT_DIR ==="
mkdir -p "$OUT_DIR"
"$BIN" --qa "$OUT_DIR"

echo "=== [6/6] Assemble contact sheets & gameplay clip ==="
make_sheet() {
    local out_path="$1"
    local img0="$2"
    local img1="$3"
    local img2="$4"
    local img3="$5"
    "$FFMPEG" -y -loglevel error \
        -i "$img0" -i "$img1" -i "$img2" -i "$img3" \
        -filter_complex "[0:v]scale=640:360[v0];[1:v]scale=640:360[v1];[2:v]scale=640:360[v2];[3:v]scale=640:360[v3];[v0][v1]hstack=inputs=2[top];[v2][v3]hstack=inputs=2[bot];[top][bot]vstack=inputs=2[out]" \
        -map "[out]" "$out_path"
}

make_sheet "$OUT_DIR/sheet_play.png" \
    "$OUT_DIR/10_launch.png" \
    "$OUT_DIR/12_play_seed19.png" \
    "$OUT_DIR/12_play_overview.png" \
    "$OUT_DIR/12_play_miner.png"

make_sheet "$OUT_DIR/sheet_world.png" \
    "$OUT_DIR/01_default_view.png" \
    "$OUT_DIR/02_core_west.png" \
    "$OUT_DIR/03_river_east.png" \
    "$OUT_DIR/04_zoom_overview.png"

make_sheet "$OUT_DIR/sheet_belts.png" \
    "$OUT_DIR/belt_p0.png" \
    "$OUT_DIR/belt_p2.png" \
    "$OUT_DIR/belt_p3.png" \
    "$OUT_DIR/belt_backed_up.png"

make_sheet "$OUT_DIR/sheet_ux.png" \
    "$OUT_DIR/ux_01_build_ghost.png" \
    "$OUT_DIR/ux_02_auto_turn_and_bridge.png" \
    "$OUT_DIR/ux_03_invalid_ghost.png" \
    "$OUT_DIR/ux_04_brownout_hud.png"

"$FFMPEG" -y -loglevel error -framerate 30 \
    -i "$OUT_DIR/clip/frame_%03d.png" \
    -c:v libx264 -pix_fmt yuv420p -movflags +faststart \
    "$OUT_DIR/gameplay_clip.mp4"

echo "=== QA artifacts written to $OUT_DIR ==="
ls -lh \
    "$OUT_DIR/sheet_play.png" \
    "$OUT_DIR/sheet_world.png" \
    "$OUT_DIR/sheet_belts.png" \
    "$OUT_DIR/sheet_ux.png" \
    "$OUT_DIR/gameplay_clip.mp4"
