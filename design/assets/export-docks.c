// Offline texture export. See core-ports.md for the source images and command.
#include <math.h>
#include <png.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int save(const char *path, uint8_t *pixels, int width, int height) {
    png_image out = {
        .version = PNG_IMAGE_VERSION, .format = PNG_FORMAT_RGBA, .width = width, .height = height};
    return png_image_write_to_file(&out, path, 0, pixels, 0, NULL);
}

static float clampf(float x, float lo, float hi) { return (x < lo) ? lo : ((x > hi) ? hi : x); }

static float smoothstepf(float e0, float e1, float x) {
    float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

/* The Core illustration has 70 px between piers. Fit each front wall
   to the 56 by 30 world unit lane spacing, taking up the excess stone
   bevel at the outer edges. Keep the compact scene's painting untouched. */
static int fit_core(uint8_t *rgba, int w, int h) {
    uint8_t *copy = malloc(w * h * 4);
    if (!copy) return 0;
    memcpy(copy, rgba, w * h * 4);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            float u = fabsf(x - 256.0f);
            float face = y + u * 0.5357f + fmaxf(u - 237, 0) * -0.07f;
            float f = smoothstepf(180, 335, face);
            float sx = 259 + (x - 256) * 0.889f + 4.6f * clampf((x - 256) / 30.0f, -1, 1);
            float sy = face - 0.50f * fabsf(sx - 259) - 34;
            if (face > 476) sy += face - 476;
            sx += copysignf(fmaxf(u - 237, 0) * 1.25f, x - 256);
            sx = x + (sx - x) * f;
            sy = y + (sy - y) * f;
            int ix = (int)sx, iy = (int)sy;
            uint8_t *pixel = rgba + (y * w + x) * 4;
            if (ix >= w - 1 || iy >= h - 1 || sy < 0 || sx < 0) {
                pixel[3] = 0;
                continue;
            }
            const uint8_t *a = copy + 4 * (iy * w + ix);
            float fx = sx - ix, fy = sy - iy;
            for (int c = 0; c < 4; ++c)
                pixel[c] = (uint8_t)((1 - fy) * ((1 - fx) * a[c] + fx * a[c + 4]) +
                                     fy * ((1 - fx) * a[c + w * 4] + fx * a[c + w * 4 + 4]));
            if (pixel[3] > 245) pixel[3] = 255;
        }
    }
    free(copy);
    return 1;
}

/* A machine end uses the regular apron at its native game scale. Continue
   the two rails, plates and skirt through the wall from one support pitch
   farther down the same belt. Leave the first foot outside the foundation.
   Bake once so even a full bank of ends costs one quad per straight tile. */
static int build_apron_end(const uint8_t *src, int w, int h) {
    uint8_t *end = calloc(w * (h + 72), 4);
    if (!end) return 0;
    for (int y = -72; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            // In source pixels the edge centre is (96,64). Project along
            // the 2:1 run for shade and clip against the near jamb.
            float depth = y - 64 + (x - 96) * 0.5f;
            float across = y - x * 0.5f;
            float ao = smoothstepf(90, 6, depth) * smoothstepf(-110, -42, across) *
                       smoothstepf(123, 80, across) * smoothstepf(-124, -66, depth);
            uint8_t *q = end + ((y + 72) * w + x) * 4;
            q[3] = 216 * ao;
            // Follow one diagonal plate across the deck and join the rail at its upright.
            int shift = (across < -10 ? x < 135 : across < 50 ? depth < 16 : x < 111) ? 96 : 0;
            int sy = y + shift / 2 + (shift && across < -10 ? 3 : 0);
            if (depth < -104 || (shift && y > x * 0.5f + 80)) continue;
            if (sy < 0 || sy >= h || x + shift >= w) continue;
            const uint8_t *p = src + (sy * w + x + shift) * 4;
            float shade = 0.16f + 0.84f * smoothstepf(-88, 52, depth - 0.15f * across);
            if (!p[3]) continue;
            for (int c = 0; c < 3; ++c)
                q[c] = (uint8_t)(p[c] * shade);
            q[3] = fmaxf(q[3], p[3] * smoothstepf(-104, -75, depth));
        }
    }
    int ok = save("belt_end.png", end, w, h + 72);
    free(end);
    return ok;
}

static int bake(const char *path, int core) {
    png_image in = {.version = PNG_IMAGE_VERSION};
    if (!png_image_begin_read_from_file(&in, path)) return 0;
    in.format = PNG_FORMAT_RGBA;
    if (in.width != (core ? 512u : 384u) || in.height != (core ? 489u : 295u)) {
        png_image_free(&in);
        return 0;
    }
    uint8_t *pixels = malloc(PNG_IMAGE_SIZE(in));
    int ok = pixels && png_image_finish_read(&in, NULL, pixels, 0, NULL);
    if (ok && core) {
        ok = fit_core(pixels, in.width, in.height) && save("core_bays.png", pixels, in.width, in.height);
    } else if (ok) {
        ok = build_apron_end(pixels, in.width, in.height);
    }
    png_image_free(&in);
    free(pixels);
    return ok;
}

int main(void) {
    if (!bake("core.png", 1) || !bake("belt_apron.png", 0)) {
        fprintf(stderr,
                "Could not export Core and belt sprites. Run from assets/sprites with the original PNGs.\n");
        return 1;
    }
    return 0;
}
