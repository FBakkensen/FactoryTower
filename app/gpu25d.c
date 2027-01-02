#define _POSIX_C_SOURCE 200809L

#include "gpu25d.h"
#include "audio3d.h"

#include <SDL3/SDL.h>
#include <webgpu/webgpu.h>
#include <webgpu/wgpu.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <png.h>
#include <jpeglib.h>

#include <math.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* =========================================================================
   GPU Structs & WGSL Shader
   ========================================================================= */

typedef struct QuadVertex {
    float pos[2];   /* Clip-space NDC (-1..1) */
    float uv[2];
    float col[4];   /* sRGB tint RGBA */
} QuadVertex;

typedef struct FrameUniforms {
    float encode_srgb;
    float time_sec;
    float pad0;
    float pad1;
} FrameUniforms;

typedef struct DrawBatch {
    int32_t tex_id;
    int32_t blend_mode;
    uint32_t first_vert;
    uint32_t vert_count;
} DrawBatch;

typedef struct GpuSpriteTex {
    WGPUTexture tex;
    WGPUTextureView view;
    WGPUBindGroup bg;
    uint32_t w;
    uint32_t h;
    int32_t cols, rows, border; /* Cache key for generated cliff stamps */
    float half_w, half_h, rear_height, front_height;
} GpuSpriteTex;

typedef struct FtGlyphInfo {
    float u0, v0, u1, v1;
    float w, h;
    float bx, by;
    float adv;
} FtGlyphInfo;

static const char *WGSL_QUAD =
"struct FrameUniforms {\n"
"    encode_srgb: f32,\n"
"    time_sec: f32,\n"
"    pad0: f32,\n"
"    pad1: f32,\n"
"};\n"
"@group(0) @binding(0) var<uniform> u: FrameUniforms;\n"
"@group(1) @binding(0) var spr_tex: texture_2d<f32>;\n"
"@group(1) @binding(1) var spr_samp: sampler;\n"
"\n"
"struct VSIn {\n"
"    @location(0) pos: vec2<f32>,\n"
"    @location(1) uv: vec2<f32>,\n"
"    @location(2) col: vec4<f32>,\n"
"};\n"
"struct VSOut {\n"
"    @builtin(position) clip: vec4<f32>,\n"
"    @location(0) uv: vec2<f32>,\n"
"    @location(1) col: vec4<f32>,\n"
"};\n"
"@vertex fn vs_main(in: VSIn) -> VSOut {\n"
"    var o: VSOut;\n"
"    o.clip = vec4<f32>(in.pos, 0.0, 1.0);\n"
"    o.uv = in.uv;\n"
"    o.col = in.col;\n"
"    return o;\n"
"}\n"
"@fragment fn fs_main(in: VSOut) -> @location(0) vec4<f32> {\n"
"    let t = textureSample(spr_tex, spr_samp, in.uv);\n"
"    let tint_lin = pow(clamp(in.col.rgb, vec3<f32>(0.0), vec3<f32>(1.0)), vec3<f32>(2.2));\n"
"    var rgb = t.rgb * tint_lin;\n"
"    let a = t.a * in.col.a;\n"
"    if (u.encode_srgb > 0.5) {\n"
"        rgb = pow(clamp(rgb, vec3<f32>(0.0), vec3<f32>(1.0)), vec3<f32>(1.0 / 2.2));\n"
"    }\n"
"    return vec4<f32>(rgb, a);\n"
"}\n"
"@group(2) @binding(0) var material_tex: texture_2d<f32>;\n"
"@group(2) @binding(1) var material_samp: sampler;\n"
"\n"
"fn hash(p: vec2f) -> f32 {\n"
"    var q = fract(p.xyx * vec3f(0.1031, 0.1030, 0.0973));\n"
"    q += dot(q, q.yzx + vec3f(33.33));\n"
"    return fract((q.x + q.y) * q.z);\n"
"}\n"
"fn noise(p: vec2f) -> f32 {\n"
"    let i = floor(p);\n"
"    // Reuse the rounded cell index. A separate fract can disagree at a join.\n"
"    let f = smoothstep(vec2f(0), vec2f(1), p - i);\n"
"    return mix(mix(hash(i), hash(i + vec2f(1,0)), f.x),\n"
"               mix(hash(i + vec2f(0,1)), hash(i + vec2f(1,1)), f.x), f.y) - 0.5;\n"
"}\n"
"// Pick a crop of the alpine painting and score how well its material fits\n"
"// this part of the plateau. Use the same mip for classification at every zoom.\n"
"fn ground_crop(id: vec2f, p: vec2f, footprint: f32, region: vec3f) -> vec4f {\n"
"    let center = vec2f(id.x + id.y * 0.5, id.y * 0.8660254);\n"
"    let offset = vec2f(hash(id + 17.0), hash(id + 43.0));\n"
"    // Favor the outer grass and rock shelves over the single central clearing.\n"
"    let shift = smoothstep(vec2f(0), vec2f(1), offset) - 0.5;\n"
"    let scale = 0.20 + 0.09 * hash(id);\n"
"    // Rotate in the plane of the ground, keeping the sun on the left.\n"
"    let angle = hash(id + 61.0) * 1.05 - 0.78;\n"
"    let turn = mat2x2f(vec2f(cos(angle), sin(angle)), vec2f(-sin(angle), cos(angle)));\n"
"    // Reserve 1 edge + sqrt(2) * 0.16 of warp on either side of the crop.\n"
"    let uv = 0.5 + shift * (1.0 - 2.46 * scale) + turn * (p - center) * scale;\n"
"    // In the alpine painting grass has little blue and scree is redder than dirt.\n"
"    let area = textureSampleLevel(spr_tex, spr_samp, uv, 4.6).rgb;\n"
"    let grass = 1.0 - smoothstep(0.24, 0.41, area.b / area.g);\n"
"    let scree = 1.0 - smoothstep(0.49, 0.565, area.g / area.r);\n"
"    let fit = dot(region, vec3f(grass, max(0.0, 1.0 - grass - scree), scree));\n"
"    let rgb = textureSampleLevel(spr_tex, spr_samp, uv, log2(footprint * scale)).rgb;\n"
"    return vec4f(rgb, fit);\n"
"}\n"
"@fragment fn fs_ground(in: VSOut) -> @location(0) vec4f {\n"
"    // Mip levels follow the unwarped world coordinates at every zoom.\n"
"    let spacing = 0.30;\n"
"    let p = in.uv / (vec2f(textureDimensions(spr_tex)) * spacing);\n"
"    let footprint = length(dpdx(in.uv)) / spacing;\n"
"    let q = p + 0.21 * vec2f(noise(p * 3.2), noise(p * 3.2 + 19.0))\n"
"              + 0.08 * vec2f(noise(p * 14.0), noise(p * 14.0 + 51.0))\n"
"              + 0.03 * vec2f(noise(p * 43.0), noise(p * 43.0 + 29.0));\n"
"    // Broad connected areas of turf, open soil and weathered scree.\n"
"    let s = mat2x2f(vec2f(0.60, 0.32), vec2f(-0.32, 0.60)) * q;\n"
"    let field = noise(s) + 0.42 * noise(q * 1.46) + 0.20 * noise(s * 6.5);\n"
"    let grass = smoothstep(-0.04, 0.18, field);\n"
"    let scree = 1.0 - smoothstep(-0.30, -0.08, field);\n"
"    let region = vec3f(grass, 1.0 - grass - scree, scree);\n"
"    // Locate the three neighboring crops on an equilateral triangle grid.\n"
"    let grid = vec2f(q.x - q.y * 0.57735027, q.y * 1.15470054);\n"
"    let cell = floor(grid);\n"
"    let f = grid - cell;\n"
"    let upper = f.x + f.y > 1.0;\n"
"    let anchor = cell + select(0.0, 1.0, upper);\n"
"    let step = select(1.0, -1.0, upper);\n"
"    let b = select(f, 1.0 - f, upper);\n"
"    let bary = vec3f(1.0 - b.x - b.y, b);\n"
"    let a = ground_crop(anchor, p, footprint, region);\n"
"    let x = ground_crop(anchor + vec2f(step, 0), p, footprint, region);\n"
"    let y = ground_crop(anchor + vec2f(0, step), p, footprint, region);\n"
"    // Fade material preference to zero at the opposite edge. Since the peak\n"
"    // is at least 1/3, a crop with zero barycentric weight cannot contribute.\n"
"    let affinity = smoothstep(vec3f(0), vec3f(0.26), bary) * vec3f(a.a, x.a, y.a);\n"
"    let score = bary + affinity * 0.84;\n"
"    let peak = max(score.x, max(score.y, score.z));\n"
"    let weights = smoothstep(vec3f(peak - 0.31), vec3f(peak), score);\n"
"    let w = weights / dot(weights, vec3f(1.0));\n"
"    var rgb = a.rgb * w.x + x.rgb * w.y + y.rgb * w.z;\n"
"    // Keep sunlit stones warm even where grass fills the gaps.\n"
"    let tuft = 1.0 - smoothstep(0.20, 0.43, rgb.b / max(rgb.g, 0.001));\n"
"    rgb *= vec3f(0.92, 0.94, 1.02) + grass * vec3f(-0.16, -0.06, -0.09)\n"
"          + tuft * vec3f(-0.15, 0.0, 0.05) + scree * vec3f(0.03, -0.115, -0.13);\n"
"    rgb *= 0.87 + 0.48 * rgb.g;\n"
"    rgb *= pow(saturate(in.col.rgb), vec3f(2.2));\n"
"    if (u.encode_srgb > 0.5) { rgb = pow(saturate(rgb), vec3f(1.0 / 2.2)); }\n"
"    return vec4f(rgb, in.col.a);\n"
"}\n"
"@fragment fn fs_rock(in: VSOut) -> @location(0) vec4f {\n"
"    let p = in.col.xy;\n"
"    // The mask reaches zero at the last blocked tile, even at concave corners.\n"
"    let texel = 1.0 / vec2f(textureDimensions(material_tex));\n"
"    let at = (p * 2.0 + 0.5) * texel;\n"
"    let coverage = textureSampleLevel(material_tex, material_samp, at, 0).a;\n"
"    let back = textureSampleLevel(material_tex, material_samp, at - 1.4 * texel, 0).a;\n"
"    let chips = noise(p * 4.8) * 0.28 + noise(p * 13.0) * 0.11;\n"
"    // Recess every exposed face along the same broken contour. The mask\n"
"    // rises from 0 to 1 in half a tile and rounds off projecting tips.\n"
"    let fracture = 0.46 * noise(p * 1.7) + 0.28 * noise(p * 3.9) + chips * 0.73;\n"
"    let front = smoothstep(0.0, 0.56, back);\n"
"    let toe = coverage - clamp(0.36 + fracture, 0.09, 0.62);\n"
"    let edge = mix(smoothstep(0.06, 0.31, coverage + chips) * smoothstep(0.0, 0.08, coverage),\n"
"                   smoothstep(-0.06, 0.055, toe), front);\n"
"    let q = in.uv;\n"
"    var uv = q;\n"
"    var shade = 1.0;\n"
"    var light = in.col.z;\n"
"    var alpha = edge;\n"
"    if (in.col.w > 6.5) {\n"
"        // Project the same broken silhouette toward the shaded east face.\n"
"        // Vary its reach with the relief. On the sunny flank the shadow\n"
"        // stays tucked under the stones and leaves the soil lit.\n"
"        let reach = 0.81 + 0.48 * noise(p * 1.35);\n"
"        let shadow = textureSampleLevel(material_tex, material_samp, at - vec2f(0.88, 0.38) * reach * texel, 0).a;\n"
"        alpha = 0.59 * smoothstep(0.12, 0.64, shadow - clamp(fracture * 0.60, -0.12, 0.25));\n"
"        light = 0.012;\n"
"    } else if (in.col.w > 4.5) {\n"
"        // Painted boulders and chips settle into the exposed strip.\n"
"        let t = select(q.x, 1.0 - q.x, light < 0.0);\n"
"        light = abs(light);\n"
"        if (in.col.w > 5.5) {\n"
"            // Loose, angular fragments below the pale summit painting.\n"
"            uv = vec2f(69.0 + 157.0 * (1.0 - t), 409.0 + q.y * 145.0) / 1152.0;\n"
"            light *= 0.66;\n"
"        } else {\n"
"            uv = vec2f(0.5 + t * 0.5, 0.64 + q.y * 0.30);\n"
"        }\n"
"        alpha = smoothstep(0.0, 0.23, coverage + 0.5 * chips) * smoothstep(0.0, 0.06, coverage);\n"
"        alpha *= smoothstep(0.0, 0.21 + chips * 0.44, min(q.y, min(t, 1.0 - t)));\n"
"    } else if (in.col.w > 3.5) {\n"
"        // A single crop crosses the light break. Height is measured\n"
"        // above the nearer of the two converging ground edges.\n"
"        let x = 2.0 * q.x - 1.0;\n"
"        let h = 2.0 * (1.0 - q.y) - 0.5 * abs(x);\n"
"        let n = noise(p * 2.8) + chips;\n"
"        let span = 122.0 + 78.0 * in.col.z;\n"
"        let rise = 135.0 + 48.0 * in.col.z;\n"
"        uv = vec2f(256.0 + span * x + 7.0 * n, 476.0 - 0.53 * span * abs(x) - rise * h + 9.0 * n) / vec2f(600,520);\n"
"        alpha *= smoothstep(0.0, 0.04, h + 0.04 * n)\n"
"              * (1.0 - smoothstep(0.32, 0.78, abs(x) + 0.30 * n))\n"
"              * (1.0 - smoothstep(1.00, 1.47, h + 0.30 * n + 0.24 * (in.col.z - 0.5)));\n"
"        light = mix(1.04, 0.74, smoothstep(-0.15, 0.26, x + 0.13 * n));\n"
"    } else if (in.col.w > -0.5) {\n"
"        // Keep the full silhouette and sunlight of each painted summit.\n"
"        let index = i32(in.col.w + 0.5);\n"
"        let id = vec2f(f32(index & 1), f32(index >> 1));\n"
"        uv = (id + q) * 0.5;\n"
"        shade = 1.0 - 0.64 * smoothstep(0.42, 0.87, q.y);\n"
"        alpha *= smoothstep(0.21, 0.93, coverage + chips);\n"
"    } else if (in.col.w > -1.5) {\n"
"        // Crop through the flat quarry top to expose an uneven shelf.\n"
"        // Fade the vertical face where the ridge ends behind it.\n"
"        let st = vec2f(q.x * 6.0, in.col.z * 49.0);\n"
"        let notch = 0.14 * noise(st) + 0.07 * noise(st * 3.8) + chips * 0.18;\n"
"        let top = abs(q.x - 0.5) * 0.31 + notch + 0.05;\n"
"        let rim = 0.05 * (1.0 - back) * (1.0 - q.y);\n"
"        uv = vec2f(q.x, 0.26 + 0.745 * q.y + 0.042 * noise(st) - rim);\n"
"        shade = 1.0 - 0.58 * smoothstep(0.64, 0.94, uv.y);\n"
"        alpha *= smoothstep(top, top + 0.025, q.y) * smoothstep(-0.2, 0.35, back + 0.34 * coverage + chips);\n"
"    } else if (in.col.w < -2.5) {\n"
"        // Both flanks of the quarry paintings slope up by 0.53 per\n"
"        // pixel. Keep fissures vertical and vary the crown.\n"
"        let south = q.y < 0.0;\n"
"        let h = abs(q.y);\n"
"        let n = noise(p * 2.8) + chips;\n"
"        let crop = abs(in.col.z);\n"
"        let sunlit = in.col.z < 0.0;\n"
"        let crest = noise(vec2f(p.y - p.x, crop * 41.0));\n"
"        let crown = 1.28 + 0.35 * (crop - 0.5) + 0.28 * crest;\n"
"        let origin = 104.0 * crop * crop;\n"
"        let span = select(211.0 - 64.0 * crop, 242.0 - 0.82 * origin, south);\n"
"        let flank = origin + span * (1.0 - q.x) + 7.0 * n;\n"
"        let sx = select(302.0 + flank, 281.0 - 0.93 * flank, sunlit);\n"
"        uv = vec2f(sx, 467.0 - 0.53 * flank - 229.0 * h / crown + 8.0 * n) / vec2f(600,520);\n"
"        let side = min(q.x, 1.0 - q.x) + 0.12 * n;\n"
"        // Only project back as far as the start of this run. The same\n"
"        // screen column may hit a separate ridge across a gap.\n"
"        let end = -3.0 - in.col.w - h;\n"
"        alpha *= smoothstep(0.0, 0.056, h + 0.058 * n)\n"
"              * smoothstep(0.0, 0.09, side) * smoothstep(0.0, 0.48, end + 0.12 * n)\n"
"              * (1.0 - smoothstep(crown - 0.26, crown + 0.08, h + 0.23 * n));\n"
"        // Match both painted flanks to the sun on the south and shade on the east.\n"
"        light = select(1.17, 0.48, sunlit) + 0.27 * crop;\n"
"        if (south) { light *= 1.0 + select(0.40, 0.76, sunlit) * smoothstep(0.10, 0.38, h); }\n"
"    } else {\n"
"        uv = vec2f(0.54, 0.66) + q * vec2f(0.42, 0.22);\n"
"        alpha = smoothstep(0.04, 0.52, coverage + chips) * smoothstep(0.0, 0.16, coverage);\n"
"    }\n"
"    if (in.col.w < 4.5) { shade *= 1.0 - front * 0.54 * (1.0 - smoothstep(-0.02, 0.35, toe)); }\n"
"    let stone = textureSample(spr_tex, spr_samp, uv);\n"
"    let lum = dot(stone.rgb, vec3f(0.33, 0.56, 0.11));\n"
"    var rgb = mix(stone.rgb, vec3f(lum), 0.19) * shade * light * vec3f(1.13, 0.97, 0.87);\n"
"    if (u.encode_srgb > 0.5) { rgb = pow(saturate(rgb), vec3f(1.0 / 2.2)); }\n"
"    return vec4f(rgb, stone.a * alpha);\n"
"}\n"
"// Add lattice offsets as integers before hashing. Reassociating a float\n"
"// offset with the hash multiply can change a rock into a pool at a join.\n"
"fn river_noise(p: vec2f) -> f32 {\n"
"    let i = vec2i(floor(p));\n"
"    let f = smoothstep(vec2f(0), vec2f(1), p - vec2f(i));\n"
"    let j = i + vec2i(1);\n"
"    return mix(mix(hash(vec2f(i)), hash(vec2f(vec2i(j.x, i.y))), f.x),\n"
"               mix(hash(vec2f(vec2i(i.x, j.y))), hash(vec2f(j)), f.x), f.y) - 0.5;\n"
"}\n"
"@fragment fn fs_river(in: VSOut) -> @location(0) vec4f {\n"
"    let p = in.uv;\n"
"    let bend = river_noise(p * 0.60);\n"
"    let bar = river_noise(p * vec2f(2.4, 1.65));\n"
"    let detail = river_noise(p * 9.5);\n"
"    // Project the painted rocks into the same light and aspect as the plateau.\n"
"    let q = vec2f(p.x - p.y, (p.x + p.y) * 0.536);\n"
"    let scree = textureSample(material_tex, material_samp, q / 5.85).rgb;\n"
"    let rock = textureSample(material_tex, material_samp, q / 10.1 + 0.34).rgb;\n"
"    let cluster = river_noise(p * 0.87 + 9.4);\n"
"    let gravel = mix(scree, rock, smoothstep(-0.14, 0.07, cluster + 0.22 * bar));\n"
"    let stone = dot(gravel, vec3f(0.30, 0.59, 0.11)) - 0.44;\n"
"    let chips = 0.18 * detail - 0.34 * stone;\n"
"    let bank = in.col.x + clamp(0.65 * bend + 0.39 * bar + chips, -0.22, 0.22);\n"
"    let ford = in.col.y + 0.76 * river_noise(p * 0.83 + 4.7) + 0.54 * bar + chips;\n"
"    let shoal = smoothstep(-0.39, 0.82, ford);\n"
"    let apron = bank + 0.91 * cluster + 0.34 * bar + chips + 0.34 * shoal;\n"
"    let alpha = smoothstep(-2.0, -1.42, in.col.x) *\n"
"        max(smoothstep(-1.30, -0.12, apron), smoothstep(-0.49, -0.06, bank));\n"
"\n"
"    // Pools stay fixed in the ford. Only deep water carries moving crests.\n"
"    let flow = p + vec2f(bend * 0.37 + detail * 0.025, bar * 0.11);\n"
"    let swift = textureSample(spr_tex, spr_samp, (flow - vec2f(0, u.time_sec * 0.82)) / 5.9).rgb;\n"
"    let eddy = textureSample(spr_tex, spr_samp, (flow - vec2f(0, u.time_sec * 0.37)).yx / 4.7).rgb;\n"
"    let still = textureSample(spr_tex, spr_samp, (p + vec2f(bend, bar) * 0.17) / 5.3).rgb;\n"
"    let current = mix(still, mix(swift, eddy, 0.37 + bar * 0.34), smoothstep(0.30, 0.66, in.col.w));\n"
"    let river = current * vec3f(1.05, 0.83, 0.89) + vec3f(0.012, 0.021, 0.015);\n"
"\n"
"    // Dark damp gravel grades into shallow jade pools. Gravel bars rise\n"
"    // above the waterline in the middle of the crossing.\n"
"    let shoals = river_noise(p * vec2f(1.18, 1.82) + 8.0) + 0.41 * bar;\n"
"    let height = shoals + 0.55 * stone + 0.08 * detail\n"
"                           + 0.42 * smoothstep(0.15, 2.45, ford) - 0.046;\n"
"    let exposed = smoothstep(-0.10, 0.11, height);\n"
"    let bed = gravel * vec3f(0.91, 0.94, 0.95);\n"
"    let pool = bed * vec3f(0.18, 0.47, 0.54) + current * 0.52;\n"
"    let contact = smoothstep(-0.26, 0.03, height) * (1.0 - exposed);\n"
"    let shallows = mix(pool, bed, exposed * shoal) * (1.0 - 0.42 * contact * shoal);\n"
"    let depth = bank + 0.72 * cluster + 0.25 * bar;\n"
"    let deep = smoothstep(0.06, 0.72, depth) * (1.0 - shoal);\n"
"    let wet = smoothstep(-0.09, 0.08, bank);\n"
"    let shadow = smoothstep(-0.48, 0.0, bank) * (1.0 - smoothstep(0.0, 0.50, bank));\n"
"    let dry = bed * mix(0.53 + bend * 0.45, 0.81, shoal);\n"
"    var rgb = mix(dry, mix(shallows, river, deep), wet);\n"
"    rgb *= 1.0 - (0.49 + 0.39 * cluster) * shadow * (1.0 - shoal);\n"
"    let rapids = smoothstep(0.04, 0.22, bank) * (1.0 - smoothstep(0.20, 0.75, depth));\n"
"    let foam = smoothstep(0.15, 0.47, current.g + detail * 0.32 + bar * 0.11);\n"
"    let crest = max(rapids, 3.4 * shoal) * (1.0 - shoal);\n"
"    rgb = mix(rgb, vec3f(0.8, 0.93, 0.94), foam * wet * crest);\n"
"    if (u.encode_srgb > 0.5) { rgb = pow(saturate(rgb), vec3f(1.0 / 2.2)); }\n"
"    return vec4f(rgb, alpha);\n"
"}\n";

/* =========================================================================
   Global Engine State
   ========================================================================= */

typedef struct Engine25D {
    int initialized;
    int headless;
    uint32_t width;
    uint32_t height;
    int rt_is_srgb;

    SDL_Window *window;
    float mouse_x, mouse_y;
    SDL_MouseButtonFlags mouse_buttons;
    WGPUInstance instance;
    WGPUSurface surface;
    WGPUAdapter adapter;
    WGPUDevice device;
    WGPUQueue queue;
    WGPUTextureFormat color_format;

    WGPUTexture offscreen_tex;
    WGPUTextureView offscreen_view;
    WGPUBuffer readback_buf;
    uint32_t readback_bpr;

    WGPUBuffer uniform_buf;
    WGPUBindGroupLayout frame_bgl;
    WGPUBindGroup frame_bg;
    WGPUBindGroupLayout tex_bgl;

    WGPUSampler linear_mip_sampler;
    WGPUSampler clamp_linear_sampler;
    WGPUSampler repeat_mip_sampler;

    WGPURenderPipeline alpha_pipe;
    WGPURenderPipeline additive_pipe;
    WGPURenderPipeline river_pipe, rock_pipe, ground_pipe;

    GpuSpriteTex *textures;
    int32_t texture_count;
    uint8_t *cliff_rock[2], *cliff_soil;
    uint8_t *rock_cells;

    /* FreeType font metrics: ASCII 32..126 + extra Unicode glyphs (middot, arrow, times) */
    int font_ready;
    float font_base_px;
    float font_ascent;
    FtGlyphInfo font_glyphs[100];

    /* Per-frame camera & batched quad stream */
    float cam_x;
    float cam_y;
    float cam_zoom;
    float time_sec;

    WGPUBuffer vbuf;
    uint32_t quad_capacity;
    int frame_failed;
    QuadVertex *verts;
    uint32_t vert_count;
    DrawBatch *batches;
    uint32_t batch_count;
} Engine25D;

static Engine25D g_eng;

/* =========================================================================
   Utility Helpers
   ========================================================================= */

static WGPUStringView sv(const char *s) {
    WGPUStringView v = { s, s ? strlen(s) : 0 };
    return v;
}

static float clampf(float x, float lo, float hi) {
    return (x < lo) ? lo : ((x > hi) ? hi : x);
}

static float smoothstepf(float e0, float e1, float x) {
    float t = clampf((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

static float srgb_to_lin(float c) {
    return powf(clampf(c, 0.0f, 1.0f), 2.2f);
}

static float lin_to_srgb(float c) {
    return powf(clampf(c, 0.0f, 1.0f), 1.0f / 2.2f);
}

static uint8_t f2u8(float x) {
    int v = (int)lrintf(clampf(x, 0.0f, 1.0f) * 255.0f);
    if (v < 0) v = 0;
    if (v > 255) v = 255;
    return (uint8_t)v;
}

static float hash2d(int x, int y, uint32_t seed) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 1442695041u;
    h = (h ^ (h >> 13u)) * 1274126177u;
    return (float)((h ^ (h >> 16u)) & 0xFFFFu) / 65535.0f;
}

static float vnoise2d(float x, float y, uint32_t seed) {
    int ix = (int)floorf(x);
    int iy = (int)floorf(y);
    float fx = x - (float)ix;
    float fy = y - (float)iy;
    float ux = fx * fx * (3.0f - 2.0f * fx);
    float uy = fy * fy * (3.0f - 2.0f * fy);
    float a = hash2d(ix, iy, seed);
    float b = hash2d(ix + 1, iy, seed);
    float c = hash2d(ix, iy + 1, seed);
    float d = hash2d(ix + 1, iy + 1, seed);
    return (a + (b - a) * ux) + ((c + (d - c) * ux) - (a + (b - a) * ux)) * uy;
}

static float fbm2d(float x, float y, uint32_t seed) {
    float v = 0.0f, amp = 0.5f;
    for (int i = 0; i < 4; i++) {
        v += amp * vnoise2d(x, y, seed + (uint32_t)i * 31u);
        x = x * 2.03f + 7.1f;
        y = y * 2.03f + 13.7f;
        amp *= 0.5f;
    }
    return v;
}

/* =========================================================================
   wgpu Callbacks
   ========================================================================= */

typedef struct AdapterWait { int done; WGPUAdapter adapter; } AdapterWait;
static void on_adapter(WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView msg, void *u1, void *u2) {
    (void)u2;
    AdapterWait *w = (AdapterWait *)u1;
    if (status == WGPURequestAdapterStatus_Success) w->adapter = adapter;
    else if (msg.data) fprintf(stderr, "wgpu adapter error: %.*s\n", (int)msg.length, msg.data);
    w->done = 1;
}

typedef struct DeviceWait { int done; WGPUDevice device; } DeviceWait;
static void on_device(WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView msg, void *u1, void *u2) {
    (void)u2;
    DeviceWait *w = (DeviceWait *)u1;
    if (status == WGPURequestDeviceStatus_Success) w->device = device;
    else if (msg.data) fprintf(stderr, "wgpu device error: %.*s\n", (int)msg.length, msg.data);
    w->done = 1;
}

static void on_uncaptured_err(WGPUDevice const *dev, WGPUErrorType type, WGPUStringView msg, void *u1, void *u2) {
    (void)dev; (void)u1; (void)u2;
    fprintf(stderr, "wgpu uncaptured error (%d): %.*s\n", (int)type, (int)msg.length, msg.data ? msg.data : "");
}

typedef struct MapWait { int done; WGPUMapAsyncStatus status; } MapWait;
static void on_buf_map(WGPUMapAsyncStatus status, WGPUStringView msg, void *u1, void *u2) {
    (void)msg; (void)u2;
    MapWait *w = (MapWait *)u1;
    w->status = status;
    w->done = 1;
}

/* =========================================================================
   Image Decoders (PNG via libpng, JPEG via libjpeg) -> Straight RGBA8
   ========================================================================= */

static uint8_t *read_entire_file(const char *path, size_t *len_out) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long sz = ftell(f);
    if (sz <= 0) { fclose(f); return NULL; }
    rewind(f);
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) { fclose(f); return NULL; }
    size_t got = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (got != (size_t)sz) { free(buf); return NULL; }
    *len_out = got;
    return buf;
}

typedef struct PngMemReader {
    const uint8_t *data;
    size_t len;
    size_t pos;
} PngMemReader;

static void png_mem_read_fn(png_structp png_ptr, png_bytep out, png_size_t count) {
    PngMemReader *r = (PngMemReader *)png_get_io_ptr(png_ptr);
    if (!r || r->pos + count > r->len) {
        png_error(png_ptr, "PNG truncated");
        return;
    }
    memcpy(out, r->data + r->pos, count);
    r->pos += count;
}

static int decode_png_mem(const uint8_t *data, size_t len, uint8_t **rgba_out, uint32_t *w_out, uint32_t *h_out) {
    if (!data || len < 8 || png_sig_cmp(data, 0, 8) != 0) return 0;
    png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png) return 0;
    png_infop info = png_create_info_struct(png);
    if (!info) { png_destroy_read_struct(&png, NULL, NULL); return 0; }

    uint8_t *rgba = NULL;
    png_bytep *rows = NULL;
    if (setjmp(png_jmpbuf(png))) {
        free(rows);
        free(rgba);
        png_destroy_read_struct(&png, &info, NULL);
        return 0;
    }

    PngMemReader reader = { data, len, 0 };
    png_set_read_fn(png, &reader, png_mem_read_fn);
    png_read_info(png, info);

    png_uint_32 w = png_get_image_width(png, info);
    png_uint_32 h = png_get_image_height(png, info);
    png_byte color_type = png_get_color_type(png, info);
    png_byte bit_depth = png_get_bit_depth(png, info);
    if (w == 0 || h == 0 || w > 8192 || h > 8192) {
        png_destroy_read_struct(&png, &info, NULL);
        return 0;
    }

    if (bit_depth == 16) png_set_strip_16(png);
    if (color_type == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png);
    if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8) png_set_expand_gray_1_2_4_to_8(png);
    if (png_get_valid(png, info, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png);
    if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_gray_to_rgb(png);
    if (color_type == PNG_COLOR_TYPE_RGB || color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_PALETTE) {
        png_set_filler(png, 0xFF, PNG_FILLER_AFTER);
    }
    png_read_update_info(png, info);

    rgba = (uint8_t *)malloc((size_t)w * (size_t)h * 4u);
    rows = (png_bytep *)malloc((size_t)h * sizeof(png_bytep));
    if (!rgba || !rows) {
        free(rows); free(rgba);
        png_destroy_read_struct(&png, &info, NULL);
        return 0;
    }
    for (png_uint_32 y = 0; y < h; y++) rows[y] = rgba + (size_t)y * (size_t)w * 4u;
    png_read_image(png, rows);
    png_read_end(png, NULL);

    free(rows);
    png_destroy_read_struct(&png, &info, NULL);
    *rgba_out = rgba;
    *w_out = (uint32_t)w;
    *h_out = (uint32_t)h;
    return 1;
}

typedef struct JpegErrMgr {
    struct jpeg_error_mgr pub;
    jmp_buf env;
} JpegErrMgr;

static void jpeg_err_exit(j_common_ptr cinfo) {
    JpegErrMgr *mgr = (JpegErrMgr *)cinfo->err;
    longjmp(mgr->env, 1);
}

static int decode_jpeg_mem(const uint8_t *data, size_t len, uint8_t **rgba_out, uint32_t *w_out, uint32_t *h_out) {
    if (!data || len < 4 || data[0] != 0xFF || data[1] != 0xD8) return 0;
    struct jpeg_decompress_struct cinfo;
    JpegErrMgr jerr;
    uint8_t *rgba = NULL;
    uint8_t *scanline = NULL;

    cinfo.err = jpeg_std_error(&jerr.pub);
    jerr.pub.error_exit = jpeg_err_exit;
    if (setjmp(jerr.env)) {
        free(scanline); free(rgba);
        jpeg_destroy_decompress(&cinfo);
        return 0;
    }

    jpeg_create_decompress(&cinfo);
    jpeg_mem_src(&cinfo, data, (unsigned long)len);
    if (jpeg_read_header(&cinfo, TRUE) != JPEG_HEADER_OK) {
        jpeg_destroy_decompress(&cinfo);
        return 0;
    }
    cinfo.out_color_space = JCS_RGB;
    jpeg_start_decompress(&cinfo);

    uint32_t w = cinfo.output_width;
    uint32_t h = cinfo.output_height;
    if (w == 0 || h == 0 || w > 8192 || h > 8192) {
        jpeg_destroy_decompress(&cinfo);
        return 0;
    }
    rgba = (uint8_t *)malloc((size_t)w * (size_t)h * 4u);
    scanline = (uint8_t *)malloc((size_t)w * 3u);
    if (!rgba || !scanline) {
        free(scanline); free(rgba);
        jpeg_destroy_decompress(&cinfo);
        return 0;
    }

    while (cinfo.output_scanline < h) {
        uint32_t y = cinfo.output_scanline;
        JSAMPROW row_ptr[1] = { scanline };
        jpeg_read_scanlines(&cinfo, row_ptr, 1);
        uint8_t *dst = rgba + (size_t)y * (size_t)w * 4u;
        for (uint32_t x = 0; x < w; x++) {
            dst[x * 4u + 0u] = scanline[x * 3u + 0u];
            dst[x * 4u + 1u] = scanline[x * 3u + 1u];
            dst[x * 4u + 2u] = scanline[x * 3u + 2u];
            dst[x * 4u + 3u] = 255u;
        }
    }
    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
    free(scanline);

    *rgba_out = rgba;
    *w_out = w;
    *h_out = h;
    return 1;
}

static int load_image_file(const char *rel_path, uint8_t **rgba_out, uint32_t *w_out, uint32_t *h_out) {
    char buf[512];
    const char *prefixes[] = { "", "../", "/home/fbakkensen/repos/FactoryTower/", NULL };
    uint8_t *raw = NULL;
    size_t len = 0;
    for (int i = 0; prefixes[i]; i++) {
        snprintf(buf, sizeof(buf), "%s%s", prefixes[i], rel_path);
        raw = read_entire_file(buf, &len);
        if (raw) break;
    }
    if (!raw) {
        fprintf(stderr, "error: could not open sprite file '%s'\n", rel_path);
        return 0;
    }
    int ok = 0;
    if (len >= 8 && png_sig_cmp(raw, 0, 8) == 0) {
        ok = decode_png_mem(raw, len, rgba_out, w_out, h_out);
    } else if (len >= 4 && raw[0] == 0xFF && raw[1] == 0xD8) {
        ok = decode_jpeg_mem(raw, len, rgba_out, w_out, h_out);
    }
    free(raw);
    return ok;
}

/* =========================================================================
   Mipmapped RGBA8UnormSrgb Upload (Linear Alpha-Weighted Box Filter!)
   ========================================================================= */

static uint32_t calc_mip_count(uint32_t w, uint32_t h) {
    uint32_t m = 1u;
    uint32_t dim = (w > h) ? w : h;
    while (dim > 1u) {
        dim >>= 1u;
        m++;
    }
    return m;
}

static void upload_sprite_texture(
    int tex_id, const char *label,
    const uint8_t *rgba, uint32_t w, uint32_t h,
    int gen_mips, WGPUSampler sampler
) {
    uint32_t mip_count = gen_mips ? calc_mip_count(w, h) : 1u;

    WGPUTextureDescriptor td = WGPU_TEXTURE_DESCRIPTOR_INIT;
    td.label = sv(label);
    td.usage = WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopyDst;
    td.dimension = WGPUTextureDimension_2D;
    td.size = (WGPUExtent3D){ w, h, 1 };
    td.format = WGPUTextureFormat_RGBA8UnormSrgb;
    td.mipLevelCount = mip_count;
    td.sampleCount = 1;

    WGPUTexture tex = wgpuDeviceCreateTexture(g_eng.device, &td);

    uint32_t cur_w = w, cur_h = h;
    uint8_t *cur = (uint8_t *)malloc((size_t)w * (size_t)h * 4u);
    memcpy(cur, rgba, (size_t)w * (size_t)h * 4u);

    for (uint32_t level = 0; level < mip_count; level++) {
        WGPUTexelCopyTextureInfo dst = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
        dst.texture = tex;
        dst.mipLevel = level;
        WGPUTexelCopyBufferLayout layout = WGPU_TEXEL_COPY_BUFFER_LAYOUT_INIT;
        layout.bytesPerRow = cur_w * 4u;
        layout.rowsPerImage = cur_h;
        WGPUExtent3D ext = { cur_w, cur_h, 1 };
        wgpuQueueWriteTexture(g_eng.queue, &dst, cur, (size_t)cur_w * (size_t)cur_h * 4u, &layout, &ext);

        if (level + 1u >= mip_count) break;
        uint32_t nw = (cur_w > 1u) ? (cur_w >> 1u) : 1u;
        uint32_t nh = (cur_h > 1u) ? (cur_h >> 1u) : 1u;
        uint8_t *next = (uint8_t *)malloc((size_t)nw * (size_t)nh * 4u);

        for (uint32_t y = 0; y < nh; y++) {
            uint32_t sy0 = y * 2u;
            uint32_t sy1 = (sy0 + 1u < cur_h) ? (sy0 + 1u) : sy0;
            for (uint32_t x = 0; x < nw; x++) {
                uint32_t sx0 = x * 2u;
                uint32_t sx1 = (sx0 + 1u < cur_w) ? (sx0 + 1u) : sx0;
                const uint8_t *p[4] = {
                    cur + ((size_t)sy0 * cur_w + sx0) * 4u,
                    cur + ((size_t)sy0 * cur_w + sx1) * 4u,
                    cur + ((size_t)sy1 * cur_w + sx0) * 4u,
                    cur + ((size_t)sy1 * cur_w + sx1) * 4u
                };
                /* Alpha-weighted linear box filter prevents dark/grey edge halos at every mip! */
                float r_sum = 0.0f, g_sum = 0.0f, b_sum = 0.0f, a_sum = 0.0f;
                for (int k = 0; k < 4; k++) {
                    float a = (float)p[k][3] / 255.0f;
                    r_sum += srgb_to_lin((float)p[k][0] / 255.0f) * a;
                    g_sum += srgb_to_lin((float)p[k][1] / 255.0f) * a;
                    b_sum += srgb_to_lin((float)p[k][2] / 255.0f) * a;
                    a_sum += a;
                }
                uint8_t *o = next + ((size_t)y * nw + x) * 4u;
                if (a_sum > 1e-5f) {
                    o[0] = f2u8(lin_to_srgb(r_sum / a_sum));
                    o[1] = f2u8(lin_to_srgb(g_sum / a_sum));
                    o[2] = f2u8(lin_to_srgb(b_sum / a_sum));
                    o[3] = f2u8(a_sum * 0.25f);
                } else {
                    o[0] = 0; o[1] = 0; o[2] = 0; o[3] = 0;
                }
            }
        }
        free(cur);
        cur = next;
        cur_w = nw;
        cur_h = nh;
    }
    free(cur);

    WGPUTextureView view = wgpuTextureCreateView(tex, NULL);

    WGPUBindGroupEntry bge[2];
    memset(bge, 0, sizeof(bge));
    bge[0].binding = 0;
    bge[0].textureView = view;
    bge[1].binding = 1;
    bge[1].sampler = sampler;

    WGPUBindGroupDescriptor bgd = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    bgd.label = sv(label);
    bgd.layout = g_eng.tex_bgl;
    bgd.entryCount = 2;
    bgd.entries = bge;
    WGPUBindGroup bg = wgpuDeviceCreateBindGroup(g_eng.device, &bgd);

    g_eng.textures[tex_id].tex = tex;
    g_eng.textures[tex_id].view = view;
    g_eng.textures[tex_id].bg = bg;
    g_eng.textures[tex_id].w = w;
    g_eng.textures[tex_id].h = h;
}

/* =========================================================================
   Procedural Soft & Crisp Textures (Generated Once at Init)
   ========================================================================= */

static void set_px_blend(uint8_t *buf, uint32_t w, uint32_t h, int x, int y, float r, float g, float b, float a) {
    if (x < 0 || y < 0 || x >= (int)w || y >= (int)h || a <= 0.001f) return;
    uint8_t *dst = buf + ((size_t)y * w + (size_t)x) * 4u;
    float da = (float)dst[3] / 255.0f;
    float oa = a + da * (1.0f - a);
    if (oa < 1e-5f) return;
    float dr = (float)dst[0] / 255.0f;
    float dg = (float)dst[1] / 255.0f;
    float db = (float)dst[2] / 255.0f;
    dst[0] = f2u8((r * a + dr * da * (1.0f - a)) / oa);
    dst[1] = f2u8((g * a + dg * da * (1.0f - a)) / oa);
    dst[2] = f2u8((b * a + db * da * (1.0f - a)) / oa);
    dst[3] = f2u8(oa);
}

static void build_procedural_textures(void) {
    /* 0: Solid White 4x4 */
    {
        uint8_t white[4 * 4 * 4];
        memset(white, 255, sizeof(white));
        upload_sprite_texture(FT_TEX_WHITE, "tex_white", white, 4, 4, 0, g_eng.clamp_linear_sampler);
    }

    /* 8: Soft Elliptical Contact/Cast Shadow (128x128) */
    {
        const uint32_t S = 128;
        uint8_t *px = (uint8_t *)calloc((size_t)S * S * 4u, 1);
        for (uint32_t y = 0; y < S; y++) {
            float dy = (((float)y + 0.5f) / (float)S) * 2.0f - 1.0f;
            for (uint32_t x = 0; x < S; x++) {
                float dx = (((float)x + 0.5f) / (float)S) * 2.0f - 1.0f;
                float r = sqrtf(dx * dx + dy * dy);
                float g = expf(-3.1f * r * r) * smoothstepf(1.0f, 0.65f, r);
                uint8_t *p = px + ((size_t)y * S + x) * 4u;
                p[0] = 16; p[1] = 12; p[2] = 9;
                p[3] = f2u8(g);
            }
        }
        upload_sprite_texture(FT_TEX_SHADOW, "tex_shadow", px, S, S, 1, g_eng.linear_mip_sampler);
        free(px);
    }

    /* 9: Soft Warm Radial Glow (128x128, for additive furnace spill & Core glow) */
    {
        const uint32_t S = 128;
        uint8_t *px = (uint8_t *)calloc((size_t)S * S * 4u, 1);
        for (uint32_t y = 0; y < S; y++) {
            float dy = (((float)y + 0.5f) / (float)S) * 2.0f - 1.0f;
            for (uint32_t x = 0; x < S; x++) {
                float dx = (((float)x + 0.5f) / (float)S) * 2.0f - 1.0f;
                float r = sqrtf(dx * dx + dy * dy);
                float fall = powf(clampf(1.0f - r, 0.0f, 1.0f), 2.15f) * 0.78f +
                             expf(-8.5f * r * r) * 0.32f;
                fall *= smoothstepf(1.0f, 0.78f, r);
                uint8_t *p = px + ((size_t)y * S + x) * 4u;
                p[0] = 255; p[1] = 255; p[2] = 255;
                p[3] = f2u8(fall);
            }
        }
        upload_sprite_texture(FT_TEX_GLOW, "tex_glow", px, S, S, 1, g_eng.linear_mip_sampler);
        free(px);
    }

    /* 10: Soft Wispy Smoke Puff (128x128) */
    {
        const uint32_t S = 128;
        uint8_t *px = (uint8_t *)calloc((size_t)S * S * 4u, 1);
        for (uint32_t y = 0; y < S; y++) {
            float dy = (((float)y + 0.5f) / (float)S) * 2.0f - 1.0f;
            for (uint32_t x = 0; x < S; x++) {
                float dx = (((float)x + 0.5f) / (float)S) * 2.0f - 1.0f;
                float n = fbm2d(dx * 2.4f + 4.2f, dy * 2.4f + 1.9f, 77u);
                float r0 = sqrtf((dx - 0.08f) * (dx - 0.08f) + (dy + 0.06f) * (dy + 0.06f));
                float r1 = sqrtf((dx + 0.24f) * (dx + 0.24f) + (dy - 0.14f) * (dy - 0.14f));
                float r2 = sqrtf((dx - 0.22f) * (dx - 0.22f) + (dy - 0.16f) * (dy - 0.16f));
                float blob = expf(-3.4f * r0 * r0) * 0.72f +
                             expf(-4.6f * r1 * r1) * 0.48f +
                             expf(-4.8f * r2 * r2) * 0.44f;
                float r_edge = sqrtf(dx * dx + dy * dy);
                float a = blob * (0.48f + 0.72f * n) * smoothstepf(0.98f, 0.55f, r_edge);
                float shade = 0.78f + 0.18f * (-dy * 0.5f + 0.5f) + 0.08f * n;
                uint8_t *p = px + ((size_t)y * S + x) * 4u;
                p[0] = f2u8(shade * 0.98f);
                p[1] = f2u8(shade * 0.95f);
                p[2] = f2u8(shade * 0.91f);
                p[3] = f2u8(a);
            }
        }
        upload_sprite_texture(FT_TEX_SMOKE, "tex_smoke", px, S, S, 1, g_eng.linear_mip_sampler);
        free(px);
    }

    /* 11: Crisp Craggy Iron Ore Cluster (64x64) */
    {
        const uint32_t S = 64;
        uint8_t *px = (uint8_t *)calloc((size_t)S * S * 4u, 1);
        /* 4 clustered angular ore nuggets with metallic specular edges */
        const float cx[4] = { 0.00f, -0.26f, 0.27f, 0.05f };
        const float cy[4] = { -0.05f, 0.10f, 0.12f, 0.20f };
        const float rx[4] = { 0.36f, 0.26f, 0.25f, 0.24f };
        const float ry[4] = { 0.30f, 0.22f, 0.21f, 0.18f };
        for (uint32_t y = 0; y < S; y++) {
            float fy = (((float)y + 0.5f) / (float)S) * 2.0f - 1.0f;
            for (uint32_t x = 0; x < S; x++) {
                float fx = (((float)x + 0.5f) / (float)S) * 2.0f - 1.0f;
                /* Soft underside contact shadow */
                float shd = sqrtf((fx * 0.95f) * (fx * 0.95f) + ((fy - 0.28f) * 1.65f) * ((fy - 0.28f) * 1.65f));
                if (shd < 0.72f) {
                    set_px_blend(px, S, S, (int)x, (int)y, 0.05f, 0.04f, 0.03f, smoothstepf(0.72f, 0.28f, shd) * 0.55f);
                }
                float n = fbm2d(fx * 5.2f + 3.0f, fy * 5.2f + 1.5f, 19u);
                float best = 99.0f;
                float bx = 0.0f, by = 0.0f;
                for (int k = 0; k < 4; k++) {
                    float dx = (fx - cx[k]) / rx[k];
                    float dy = (fy - cy[k]) / ry[k];
                    /* Faceted diamond-ish norm */
                    float d = 0.65f * sqrtf(dx * dx + dy * dy) + 0.35f * (fabsf(dx) + fabsf(dy)) * 0.78f;
                    d += (n - 0.5f) * 0.24f;
                    if (d < best) { best = d; bx = dx; by = dy; }
                }
                if (best < 1.0f) {
                    float alpha = smoothstepf(1.0f, 0.84f, best);
                    float top_lit = clampf(0.60f - bx * 0.36f - by * 0.56f, 0.0f, 1.0f);
                    float facet = smoothstepf(0.32f, 0.78f, top_lit * (0.72f + 0.45f * n));
                    float glint = powf(clampf(top_lit * (0.72f + 0.52f * n), 0.0f, 1.0f), 2.4f);
                    float rim = smoothstepf(0.74f, 0.98f, best);
                    /* High-contrast raw iron ore: bright steely blue-silver facets + subtle warm oxide + crisp dark rim */
                    float r = (0.24f + 0.34f * facet + 0.38f * glint) * (1.0f - 0.52f * rim);
                    float g = (0.27f + 0.38f * facet + 0.40f * glint) * (1.0f - 0.52f * rim);
                    float b = (0.34f + 0.44f * facet + 0.46f * glint) * (1.0f - 0.52f * rim);
                    set_px_blend(px, S, S, (int)x, (int)y, r, g, b, alpha);
                }
            }
        }
        upload_sprite_texture(FT_TEX_ITEM_ORE, "tex_item_ore", px, S, S, 1, g_eng.linear_mip_sampler);
        free(px);
    }

    /* 12: Crisp Gleaming Beveled Isometric Iron Plate Stack (64x64) */
    {
        const uint32_t S = 64;
        uint8_t *px = (uint8_t *)calloc((size_t)S * S * 4u, 1);
        const float hw = 0.62f;
        const float hh = 0.33f;
        const float thick = 0.24f;
        for (uint32_t y = 0; y < S; y++) {
            float fy = (((float)y + 0.5f) / (float)S) * 2.0f - 1.0f;
            for (uint32_t x = 0; x < S; x++) {
                float fx = (((float)x + 0.5f) / (float)S) * 2.0f - 1.0f;
                /* Subtle contact shadow */
                float ds = fabsf(fx) / (hw * 1.12f) + fabsf(fy - 0.22f) / (hh * 1.12f);
                if (ds < 1.05f) {
                    set_px_blend(px, S, S, (int)x, (int)y, 0.04f, 0.03f, 0.02f, smoothstepf(1.05f, 0.68f, ds) * 0.50f);
                }
                /* Side extruded rim (3 stacked beveled plates) */
                float top_cy = -0.10f;
                float bot_y_edge = top_cy + hh * (1.0f - fabsf(fx) / hw);
                if (fabsf(fx) <= hw + 0.02f && fy >= bot_y_edge - 0.02f && fy <= bot_y_edge + thick + 0.02f) {
                    float ax = smoothstepf(hw + 0.02f, hw - 0.02f, fabsf(fx));
                    float ay = smoothstepf(bot_y_edge + thick + 0.02f, bot_y_edge + thick - 0.02f, fy);
                    float seam = fabsf(sinf(((fy - bot_y_edge) / thick) * (float)M_PI * 3.0f));
                    float seam_dark = 0.72f + 0.28f * smoothstepf(0.12f, 0.35f, seam);
                    float is_left = (fx < 0.0f) ? 1.0f : 0.0f;
                    float base = (is_left > 0.5f ? 0.66f : 0.44f) * seam_dark;
                    if (fabsf(fx) > hw - 0.05f || fy > bot_y_edge + thick - 0.04f) base *= 0.48f;
                    set_px_blend(px, S, S, (int)x, (int)y, base * 0.96f, base * 0.99f, base * 1.04f, ax * ay);
                }
                /* Top beveled isometric diamond face */
                float dtop = fabsf(fx) / hw + fabsf(fy - top_cy) / hh;
                if (dtop < 1.04f) {
                    float a = smoothstepf(1.04f, 0.93f, dtop);
                    float sheen = clampf(0.88f - fx * 0.18f - (fy - top_cy) * 0.25f, 0.68f, 1.0f);
                    /* Subtle metallic stamped panel groove */
                    float groove = (fabsf(dtop - 0.72f) < 0.05f) ? 0.80f : 1.0f;
                    float border = (dtop > 0.88f) ? 0.55f : 1.0f;
                    float v = sheen * groove * border;
                    set_px_blend(px, S, S, (int)x, (int)y, v * 0.95f, v * 0.98f, v * 1.02f, a);
                }
            }
        }
        upload_sprite_texture(FT_TEX_ITEM_PLATE, "tex_item_plate", px, S, S, 1, g_eng.linear_mip_sampler);
        free(px);
    }

    /* 13: Crisp Faceted Coal Lump (64x64) */
    {
        const uint32_t S = 64;
        uint8_t *px = (uint8_t *)calloc((size_t)S * S * 4u, 1);
        for (uint32_t y = 0; y < S; y++) {
            float fy = (((float)y + 0.5f) / (float)S) * 2.0f - 1.0f;
            for (uint32_t x = 0; x < S; x++) {
                float fx = (((float)x + 0.5f) / (float)S) * 2.0f - 1.0f;
                float n = fbm2d(fx * 4.5f + 8.0f, fy * 4.5f + 3.0f, 53u);
                float d = 0.60f * sqrtf(fx * fx + (fy * 1.15f) * (fy * 1.15f)) +
                          0.40f * (fabsf(fx) + fabsf(fy * 1.15f)) * 0.78f + (n - 0.5f) * 0.22f;
                if (d < 0.70f) {
                    float a = smoothstepf(0.70f, 0.58f, d);
                    float lit = clampf(0.45f - fx * 0.4f - fy * 0.5f, 0.0f, 1.0f);
                    float spec = powf(lit * (0.6f + 0.6f * n), 5.0f);
                    float r = 0.07f + 0.11f * lit + 0.28f * spec;
                    float g = 0.08f + 0.12f * lit + 0.30f * spec;
                    float b = 0.10f + 0.14f * lit + 0.36f * spec;
                    set_px_blend(px, S, S, (int)x, (int)y, r, g, b, a);
                }
            }
        }
        upload_sprite_texture(FT_TEX_ITEM_COAL, "tex_item_coal", px, S, S, 1, g_eng.linear_mip_sampler);
        free(px);
    }

    /* 16: Crisp Glowing Directional Arrow pointing +X (64x64) */
    {
        const uint32_t S = 64;
        uint8_t *px = (uint8_t *)calloc((size_t)S * S * 4u, 1);
        for (uint32_t y = 0; y < S; y++) {
            float fy = (((float)y + 0.5f) / (float)S) * 2.0f - 1.0f;
            for (uint32_t x = 0; x < S; x++) {
                float fx = (((float)x + 0.5f) / (float)S) * 2.0f - 1.0f;
                /* Sleek directional arrow: shaft + sharp arrowhead pointing +X */
                float shaft_sdf = fmaxf(fabsf(fy) - 0.16f, fmaxf(-0.72f - fx, fx - 0.18f));
                float head_sdf = fmaxf(fabsf(fy) - (0.76f - fx) * 0.72f, -0.04f - fx);
                float sdf = fminf(shaft_sdf, head_sdf);
                float core = smoothstepf(0.05f, -0.04f, sdf);
                float halo = smoothstepf(0.28f, -0.02f, sdf) * 0.45f;
                float a = clampf(core + halo, 0.0f, 1.0f);
                uint8_t *p = px + ((size_t)y * S + x) * 4u;
                p[0] = 255; p[1] = 255; p[2] = 255;
                p[3] = f2u8(a);
            }
        }
        upload_sprite_texture(FT_TEX_ARROW, "tex_arrow", px, S, S, 1, g_eng.linear_mip_sampler);
        free(px);
    }

    /* 17: Crisp Anti-Aliased Isometric Tile Diamond Frame (128x128) */
    {
        const uint32_t S = 128;
        uint8_t *px = (uint8_t *)calloc((size_t)S * S * 4u, 1);
        for (uint32_t y = 0; y < S; y++) {
            float fy = fabsf((((float)y + 0.5f) / (float)S) * 2.0f - 1.0f);
            for (uint32_t x = 0; x < S; x++) {
                float fx = fabsf((((float)x + 0.5f) / (float)S) * 2.0f - 1.0f);
                float d = fx + fy;
                float border = smoothstepf(0.060f, 0.015f, fabsf(d - 0.92f));
                float fill = (d < 0.92f) ? 0.14f : 0.0f;
                float a = clampf(border * 0.95f + fill, 0.0f, 1.0f);
                uint8_t *p = px + ((size_t)y * S + x) * 4u;
                p[0] = 255; p[1] = 255; p[2] = 255;
                p[3] = f2u8(a);
            }
        }
        upload_sprite_texture(FT_TEX_ISO_DIAMOND, "tex_iso_diamond", px, S, S, 1, g_eng.linear_mip_sampler);
        free(px);
    }

    /* 18: Natural Mineral Ore Patch Decal (128x128) */
    {
        const uint32_t S = 128;
        uint8_t *px = (uint8_t *)calloc((size_t)S * S * 4u, 1);
        const float ox[7] = { 0.00f, -0.32f, 0.30f, -0.16f, 0.18f, -0.44f, 0.42f };
        const float oy[7] = { 0.00f, -0.10f, 0.12f, 0.28f, -0.26f, 0.16f, -0.14f };
        const float orad[7] = { 0.22f, 0.18f, 0.17f, 0.16f, 0.15f, 0.13f, 0.12f };
        for (uint32_t y = 0; y < S; y++) {
            float fy = (((float)y + 0.5f) / (float)S) * 2.0f - 1.0f;
            for (uint32_t x = 0; x < S; x++) {
                float fx = (((float)x + 0.5f) / (float)S) * 2.0f - 1.0f;
                float d_iso = fabsf(fx) + fabsf(fy);
                if (d_iso > 0.98f) continue;
                float n = fbm2d(fx * 5.0f + 2.1f, fy * 5.0f + 6.3f, 307u);
                float mask = smoothstepf(0.96f, 0.65f, d_iso);
                /* Subtle mineral dust base */
                set_px_blend(px, S, S, (int)x, (int)y, 0.52f, 0.54f, 0.56f, mask * (0.14f + 0.20f * n));
                for (int k = 0; k < 7; k++) {
                    float dx = (fx - ox[k]) / orad[k];
                    float dy = (fy - oy[k]) / (orad[k] * 0.68f);
                    float dd = sqrtf(dx * dx + dy * dy) + (n - 0.5f) * 0.30f;
                    if (dd < 1.0f) {
                        float a = smoothstepf(1.0f, 0.72f, dd) * mask;
                        float lit = clampf(0.62f - dx * 0.35f - dy * 0.45f, 0.18f, 1.0f);
                        set_px_blend(px, S, S, (int)x, (int)y, lit, lit, lit, a * 0.90f);
                    }
                }
            }
        }
        upload_sprite_texture(FT_TEX_ORE_VEIN, "tex_ore_vein", px, S, S, 1, g_eng.linear_mip_sampler);
        free(px);
    }

    /* 19: Crisp Lightning Bolt Icon (64x64) */
    {
        const uint32_t S = 64;
        uint8_t *px = (uint8_t *)calloc((size_t)S * S * 4u, 1);
        /* Two crisp triangles forming an industrial lightning bolt */
        for (uint32_t y = 0; y < S; y++) {
            float fy = ((float)y + 0.5f) / (float)S;
            for (uint32_t x = 0; x < S; x++) {
                float fx = ((float)x + 0.5f) / (float)S;
                int hit = 0;
                /* Upper blade: y in [0.08..0.54], slanted left->right */
                if (fy >= 0.08f && fy <= 0.54f) {
                    float t = (fy - 0.08f) / 0.46f;
                    float x_left = 0.56f - t * 0.36f;
                    float x_right = 0.68f - t * 0.12f;
                    if (fx >= x_left && fx <= x_right) hit = 1;
                }
                /* Lower blade: y in [0.46..0.92] */
                if (fy >= 0.46f && fy <= 0.92f) {
                    float t = (fy - 0.46f) / 0.46f;
                    float x_left = 0.44f - t * 0.14f;
                    float x_right = 0.80f - t * 0.46f;
                    if (fx >= x_left && fx <= x_right) hit = 1;
                }
                if (hit) {
                    uint8_t *p = px + ((size_t)y * S + x) * 4u;
                    p[0] = 255; p[1] = 255; p[2] = 255; p[3] = 255;
                }
            }
        }
        upload_sprite_texture(FT_TEX_BOLT_ICON, "tex_bolt_icon", px, S, S, 1, g_eng.linear_mip_sampler);
        free(px);
    }
}

/* =========================================================================
   Load Custom Sprites & Build Anti-Aliased FreeType Font Atlas
   ========================================================================= */

static void sample_rgba_bilinear_lin(
    const uint8_t *rgba, uint32_t w, uint32_t h,
    float fx, float fy, float out_lin[3]
) {
    fx = clampf(fx, 0.0f, (float)(w - 1u));
    fy = clampf(fy, 0.0f, (float)(h - 1u));
    uint32_t x0 = (uint32_t)floorf(fx);
    uint32_t y0 = (uint32_t)floorf(fy);
    uint32_t x1 = (x0 + 1u < w) ? (x0 + 1u) : x0;
    uint32_t y1 = (y0 + 1u < h) ? (y0 + 1u) : y0;
    float tx = fx - (float)x0;
    float ty = fy - (float)y0;

    const uint8_t *p00 = rgba + ((size_t)y0 * w + x0) * 4u;
    const uint8_t *p10 = rgba + ((size_t)y0 * w + x1) * 4u;
    const uint8_t *p01 = rgba + ((size_t)y1 * w + x0) * 4u;
    const uint8_t *p11 = rgba + ((size_t)y1 * w + x1) * 4u;

    float w00 = (1.0f - tx) * (1.0f - ty);
    float w10 = tx * (1.0f - ty);
    float w01 = (1.0f - tx) * ty;
    float w11 = tx * ty;

    for (int c = 0; c < 3; c++) {
        out_lin[c] =
            srgb_to_lin((float)p00[c] / 255.0f) * w00 +
            srgb_to_lin((float)p10[c] / 255.0f) * w10 +
            srgb_to_lin((float)p01[c] / 255.0f) * w01 +
            srgb_to_lin((float)p11[c] / 255.0f) * w11;
    }
}

/* Synthesize a genuinely seamless 512x512 tileable Alpine Ground texture from the
   clean open dirt/grass plateau crop of our custom terrain_zone1.jpg (zero mirrors!). */
static void synthesize_ground_tile(const uint8_t *src_rgba, uint32_t sw, uint32_t sh) {
    const uint32_t S = 512u;
    uint8_t *tile = (uint8_t *)malloc((size_t)S * S * 4u);
    if (!tile) return;

    /* Clean open dirt/grass plateau crop in terrain_zone1.jpg (1344x756):
       Square pixel patch (340x340) centered at u=0.395, v=0.675 -> zero cliffs, trees, or river! */
    float crop_size = fminf((float)sw * 0.255f, (float)sh * 0.450f);
    float cx = (float)sw * 0.395f;
    float cy = (float)sh * 0.675f;
    float x0 = cx - crop_size * 0.5f;
    float y0 = cy - crop_size * 0.5f;

    /* 4 torus-shifted taps eliminate edge seams AND mid-edge pinch points cleanly! */
    const float off_u[4] = { 0.0f, 0.5f, 0.0f, 0.5f };
    const float off_v[4] = { 0.0f, 0.0f, 0.5f, 0.5f };
    const uint32_t seeds[4] = { 131u, 257u, 389u, 521u };

    for (uint32_t y = 0; y < S; y++) {
        float fv = ((float)y + 0.5f) / (float)S;
        for (uint32_t x = 0; x < S; x++) {
            float fu = ((float)x + 0.5f) / (float)S;
            float r_acc = 0.0f, g_acc = 0.0f, b_acc = 0.0f, w_acc = 0.0f;

            for (int k = 0; k < 4; k++) {
                float uk = fu + off_u[k];
                if (uk >= 1.0f) uk -= 1.0f;
                float vk = fv + off_v[k];
                if (vk >= 1.0f) vk -= 1.0f;

                /* Strictly 0.0 on all 4 patch boundaries, peaking smoothly at patch center */
                float base = sinf((float)M_PI * uk) * sinf((float)M_PI * vk);
                /* Organic noise modulation keeps blend edges irregular & rock/grass crisp */
                float n = fbm2d(uk * 7.5f + 1.3f, vk * 7.5f + 2.7f, seeds[k]);
                float wk = base * (0.72f + 0.56f * n);
                wk = wk * wk * wk;

                if (wk > 1e-6f) {
                    float col[3];
                    sample_rgba_bilinear_lin(
                        src_rgba, sw, sh,
                        x0 + uk * crop_size,
                        y0 + vk * crop_size,
                        col
                    );
                    r_acc += col[0] * wk;
                    g_acc += col[1] * wk;
                    b_acc += col[2] * wk;
                    w_acc += wk;
                }
            }

            float inv_w = (w_acc > 1e-6f) ? (1.0f / w_acc) : 1.0f;
            uint8_t *dst = tile + ((size_t)y * S + x) * 4u;
            dst[0] = f2u8(lin_to_srgb(r_acc * inv_w));
            dst[1] = f2u8(lin_to_srgb(g_acc * inv_w));
            dst[2] = f2u8(lin_to_srgb(b_acc * inv_w));
            dst[3] = 255u;
        }
    }

    upload_sprite_texture(FT_TEX_GROUND_TILE, "tex_ground_tile", tile, S, S, 1, g_eng.repeat_mip_sampler);
    g_eng.cliff_soil = tile;
}

/* The old painting has a turquoise stream running across buildable land.
   Key out its cool water and whitecaps in source space before compositing
   any copies. Restrict the key to the painted gully to preserve cliff shadows. */
static void dry_quarry_floor(uint8_t *src, uint32_t w, uint32_t h,
                             const uint8_t *gravel, uint32_t gw, uint32_t gh) {
    for (uint32_t y = 0; y < h; ++y) {
        float v = (float)y / h;
        float gully = 0.52f + v * (1.0f - 0.80f * v);
        for (uint32_t x = w * 40 / 100; x < w; ++x) {
            uint8_t *p = src + (y * w + x) * 4;
            float cool = smoothstepf(0.13f, 0.08f, fabsf((float)x / w - gully));
            cool *= smoothstepf(-23, -10, p[1] - p[0]) * smoothstepf(-39, -25, p[2] - p[1]);
            cool *= smoothstepf(28, 57, p[1]);
            if (cool <= 0) continue;
            const uint8_t *stone = gravel + ((y * 2 % gh) * gw + x % gw) * 4;
            const uint8_t *soil = g_eng.cliff_soil + ((y % 512) * 512 + x % 512) * 4;
            float shade = 0.32f + 0.40f * smoothstepf(35, 115, p[1]);
            for (int c = 0; c < 3; ++c) {
                float scree = 0.63f * stone[c] + 0.37f * soil[c];
                p[c] = (uint8_t)lrintf(p[c] + cool * (scree * shade - p[c]));
            }
        }
    }
}

/* Each pixel of the painted plateau spans 8/7 world units. Assemble the
   opening, western rim and eastern crossing at native resolution so the
   cliffs keep their proportions all the way down to the bridge. */
static uint8_t *compose_zone1_terrain(const uint8_t *src, uint32_t sw, uint32_t sh,
                                      uint32_t *out_w, uint32_t *out_h) {
    // Match TERRAIN_W/H and TERRAIN_X0/Y0 in engine.blood.
    const uint32_t width = 2240, height = 1260;
    uint8_t *canvas = calloc((size_t)width * height, 4);
    if (!canvas) return NULL;

    // Offsets in canvas pixels. Use just the northwest cliffs for the
    // Core and the southeast canyon for the auto-bridge.
    const int layers[][2] = { {-60, -18}, {481, 38}, {770, 407} };
    for (int layer = 0; layer < 3; layer++) {
        for (int sy = 0; sy < (int)sh; sy++) {
            int y = sy + layers[layer][1];
            if (y < 0 || y >= (int)height) continue;
            for (int sx = 0; sx < (int)sw; sx++) {
                int x = sx + layers[layer][0];
                if (x < 0 || x >= (int)width) continue;
                float noise = (vnoise2d(x * 0.015f, y * 0.015f, 419u) - 0.5f) * 34.0f;
                float dx = fminf(sx, sw - 1 - sx);
                float dy = fminf(sy, sh - 1 - sy);
                float edge = fminf(fminf(x, width - 1 - x), fminf(y, height - 1 - y));
                float a = smoothstepf(0, 76 + noise, dx) * smoothstepf(0, 64 + noise, dy);
                a *= smoothstepf(0, 82 + noise, edge);
                if (layer == 0) {
                    a *= smoothstepf(385, 285, sy + 0.24f * sx + noise);
                    a *= smoothstepf(640, 490, x + noise);
                } else if (layer == 1) {
                    a *= smoothstepf(770, 640, sy + noise);
                    // Cut off the southbound bend where the eastern gorge takes over.
                    a *= 1 - smoothstepf(680, 865, sx + noise) * smoothstepf(490, 555, sy + noise);
                } else {
                    // Feather the dry gorge behind the pine.
                    float fade = 100 + 65 * smoothstepf(910, 1100, sx);
                    a *= smoothstepf(80, fade, sy + noise);
                    a *= smoothstepf(580, 680, sx + noise);
                }
                if (a <= 0) continue;
                const uint8_t *s = src + ((size_t)sy * sw + sx) * 4;
                uint8_t *d = canvas + ((size_t)y * width + x) * 4;
                // Store straight alpha for the sprite mipmap generator.
                float under = (1 - a) * d[3] / 255.0f;
                for (int c = 0; c < 3; c++)
                    d[c] = (uint8_t)lrintf((s[c] * a + d[c] * under) / (a + under));
                d[3] = f2u8(a + under);
            }
        }
    }
    *out_w = width;
    *out_h = height;
    return canvas;
}

/* The Y lies on a 2:1 diamond centered at (192,95) in the 384x235
   sprite. Reflect only the inset deck, leaving the rim and feet upright. */
static void reflect_splitter_deck(uint8_t *rgba, uint32_t w, uint32_t h) {
    const uint32_t cy = h * 95 / 235;
    for (uint32_t y = 0; y < cy; y++) {
        uint32_t inset = w * 18 / 384 + (cy - y) * (w / 2) / cy;
        for (uint32_t x = inset; x < w - inset; x++) {
            uint8_t *top = rgba + ((size_t)y * w + x) * 4;
            uint8_t *bottom = rgba + ((size_t)(2 * cy - 1 - y) * w + x) * 4;
            uint8_t tmp[4];
            memcpy(tmp, top, 4);
            memcpy(top, bottom, 4);
            memcpy(bottom, tmp, 4);
        }
    }
}

/* Cache coarse alpha coverage once, before the decoded sprites are freed.
   A mask cell is at most five world pixels across at the current art scale. */
static uint64_t coverage[FT_TEX_COUNT][64];

static int is_structure_sprite(int32_t tex) {
    return (tex >= FT_TEX_CORE && tex <= FT_TEX_WALL) ||
           (tex >= FT_TEX_CORE_BAYS && tex <= FT_TEX_SMELTER_OUTER) ||
           tex == FT_TEX_PRESS_INNER || tex == FT_TEX_PRESS_OUTER;
}

int32_t ft_sprite_overlap(int32_t tex, float x, float y, float rx, float ry) {
    if (!is_structure_sprite(tex) || x + rx <= 0 || x - rx >= 1 ||
        y + ry <= 0 || y - ry >= 1) return 0;
    if (!g_eng.textures) return 1; /* Input-only tests without a GPU use the quad. */
    for (int row = (int)fmaxf(0, (y - ry) * 64); row < 64 && row < (y + ry) * 64; ++row) {
        float dy = fmaxf(0, fabsf(row + 0.5f - y * 64) - 0.5f);
        float span = rx * (64 - dy / ry);
        int left = (int)fmaxf(0, x * 64 - span);
        int right = (int)fminf(63, x * 64 + span);
        if (left <= right && (coverage[tex][row] & (UINT64_MAX << left) & (UINT64_MAX >> (63 - right)))) return 1;
    }
    return 0;
}

/* Bake one pitch of two inward-turning crusher rolls once at load.
   Coordinates are in the painted hopper's 512x448 reference frame. The
   original ore, end bearings and front rim mask the moving steel. */
typedef struct { float x, y, depth; } CrusherPoint;

static CrusherPoint roll_point(int side, float axis, float angle, float radius) {
    float x = radius * sinf(angle), y = -radius * cosf(angle);
    return (CrusherPoint){
        (side ? 346 : 214) + (side ? -1 : 1) * (0.90f*x + 0.39f*axis),
        (side ? 157 : 168) + y + 0.21f*x - 0.27f*axis,
        axis - 0.39f*x + 0.27f*y
    };
}

static void crusher_face(uint8_t *frame, float *depth, const uint8_t *paint,
                         CrusherPoint a, CrusherPoint b, CrusherPoint c, float light) {
    float dx = b.x-a.x, dy = b.y-a.y, ex = c.x-a.x, ey = c.y-a.y;
    float det = dx*ey - dy*ex;
    if (fabsf(det) < 0.001f) return;
    int x0 = (int)fminf(a.x, fminf(b.x,c.x)), x1 = (int)fmaxf(a.x, fmaxf(b.x,c.x));
    int y0 = (int)fminf(a.y, fminf(b.y,c.y)), y1 = (int)fmaxf(a.y, fmaxf(b.y,c.y));
    for (int sy = 2*y0; sy < 2*(y1+1); ++sy) {
        for (int sx = 2*x0; sx < 2*(x1+1); ++sx) {
            float x = 0.5f*sx + 0.25f, y = 0.5f*sy + 0.25f;
            if (x < 168 || x > 375 || y < 82 || y > 186) continue;
            float rim = 186 - (x < 259 ? 0.47f : 0.365f)*fabsf(x-259);
            if (y > rim || y < 124 - (x-177)*0.231f || y < 82 + (x-324)*0.59f) continue;
            float u = ((x-a.x)*ey - (y-a.y)*ex)/det;
            float v = (dx*(y-a.y) - dy*(x-a.x))/det;
            if (u < 0 || v < 0 || u+v > 1) continue;
            float z = a.depth + u*(b.depth-a.depth) + v*(c.depth-a.depth);
            int i = (sy-96)*512 + sx-256;
            if (depth[i] < z) continue;
            depth[i] = z;
            // Keep the original painted steel grain and warm worn edges.
            const uint8_t *src = paint + 4*((sy/2)*512+sx/2);
            uint8_t *dst = frame + 4*i;
            float recess = fminf(1, fabsf(x-280)*0.053f);
            float shade = light * (1 - 0.003f*fmaxf(0,z)) * (0.25f + 0.75f*recess);
            // The original hubs sit in front of the steel rolls.
            float hx = x < 275 ? x-212 : 350-x;
            float hy = y - (x < 275 ? 166 : 159) - 0.25f*hx;
            float blend = fminf(1, fmaxf(0, (hx*hx+hy*hy - 1550)*0.004f));
            blend *= fminf(1, (rim-y)*0.22f);
            blend *= fminf(1, fmaxf(0, (178-y)*0.0625f));
            for (int k = 0; k < 3; ++k) {
                float metal = 95-9*k + 0.78f*src[k];
                dst[k] = (uint8_t)fminf(255, 12 + shade*metal + 0.14f*src[k]);
            }
            dst[3] = (uint8_t)(255*blend);
        }
    }
}

static int build_crusher_atlas(const uint8_t *paint) {
    uint8_t *atlas = calloc(1024*640, 4);
    float *depth = malloc(512*320*sizeof(float));
    uint8_t *frame = malloc(512*320*4);
    if (!atlas || !depth || !frame) { free(frame); free(depth); free(atlas); return 0; }
    const float pitch = 6.283185307f / 12;
    // Alternating cutter rings. Each tooth has a steep bite, a bevel,
    // a narrow polished land and a long trailing face.
    const float phase[] = {0, 0.20f, 0.26f, 0.36f, 0.87f, 1};
    const float radius[] = {41, 54, 55, 55, 41, 41};
    const float shade[] = {0.14f, 1.14f, 0.95f, 0.68f, 0.14f};
    for (int f = 0; f < 16; ++f) {
        for (int i = 0; i < 512*320; ++i) depth[i] = 1000;
        memset(frame, 0, 512*320*4);
        for (int side = 0; side < 2; ++side) {
            for (int ring = 0; ring < 4; ++ring) {
                float axis = 8 + ring*16;
                CrusherPoint hub = roll_point(side, axis, 0, 0);
                for (int tooth = 0; tooth < 12; ++tooth) {
                    float base = pitch * (tooth + f/16.0f + side*0.5f + ring*0.15f);
                    for (int k = 0; k < 5; ++k) {
                        float t = base + phase[k]*pitch, r = base + phase[k+1]*pitch;
                        CrusherPoint a = roll_point(side,axis,t,radius[k]);
                        CrusherPoint b = roll_point(side,axis,r,radius[k+1]);
                        CrusherPoint c = roll_point(side,axis+14,r,radius[k+1]);
                        CrusherPoint d = roll_point(side,axis+14,t,radius[k]);
                        float lit = shade[k] * fmaxf(0.18f, 0.47f + 0.62f*cosf(t-0.18f));
                        crusher_face(frame,depth,paint,hub,a,b,0.24f);
                        crusher_face(frame,depth,paint,a,b,c,lit);
                        crusher_face(frame,depth,paint,c,d,a,lit);
                    }
                }
            }
        }
        // Downsample the four subpixel samples, weighted by coverage.
        uint8_t *tile = atlas + 4*((f/4)*160*1024+(f%4)*256);
        for (int y = 0; y < 160; ++y) {
            for (int x = 0; x < 256; ++x) {
                uint8_t *dst = tile + 4*(y*1024+x);
                unsigned sum[4] = {0};
                for (int i = 0; i < 4; ++i) {
                    const uint8_t *src = frame + 4*((2*y+i/2)*512 + 2*x+i%2);
                    for (int k = 0; k < 3; ++k) sum[k] += src[k]*src[3];
                    sum[3] += src[3];
                }
                if (!sum[3]) continue;
                for (int k = 0; k < 3; ++k) dst[k] = sum[k]/sum[3];
                dst[3] = sum[3]/4;
            }
        }
    }
    free(frame);
    upload_sprite_texture(FT_TEX_DRUMS, "tex_crusher_rolls", atlas, 1024, 640, 1, g_eng.linear_mip_sampler);
    free(depth);
    free(atlas);
    return 1;
}

static int load_disk_sprites(void) {
    struct { int id; const char *path; const char *label; } list[] = {
        { FT_TEX_RIVER_WATER, "assets/sprites/river_water.png", "tex_river_water" },
        { FT_TEX_TERRAIN, "assets/sprites/terrain_zone1.jpg", "tex_terrain" },
        { FT_TEX_ALPINE_GROUND, "assets/sprites/alpine_ground.png", "tex_alpine_ground" },
        { FT_TEX_ALPINE_DETAILS, "assets/sprites/alpine_details.png", "tex_alpine_details" },
        { FT_TEX_ALPINE_OUTCROPS, "assets/sprites/alpine_outcrops.png", "tex_alpine_outcrops" },
        { FT_TEX_CLIFF,   "assets/sprites/cliff.png",         "tex_cliff" },
        { FT_TEX_CLIFF_JOIN, "assets/sprites/cliff_join.png", "tex_cliff_join" },
        { FT_TEX_CORE,    "assets/sprites/core.png",          "tex_core" },
        { FT_TEX_SMELTER, "assets/sprites/smelter.png",       "tex_smelter" },
        { FT_TEX_CORE_BAYS, "assets/sprites/core_bays.png", "tex_core_bays" },
        { FT_TEX_PRESS_INNER, "assets/sprites/press_inner.png", "tex_press_inner" },
        { FT_TEX_PRESS_OUTER, "assets/sprites/press_outer.png", "tex_press_outer" },
        { FT_TEX_ITEM_SHELL, "assets/sprites/shell.png", "tex_item_shell" },
        { FT_TEX_SMELTER_INNER, "assets/sprites/smelter_inner.png", "tex_smelter_inner" },
        { FT_TEX_SMELTER_OUTER, "assets/sprites/smelter_outer.png", "tex_smelter_outer" },
        { FT_TEX_MINER_INNER, "assets/sprites/miner_inner.png", "tex_miner_inner" },
        { FT_TEX_MINER_OUTER, "assets/sprites/miner_outer.png", "tex_miner_outer" },
        { FT_TEX_MINER,   "assets/sprites/miner.png",         "tex_miner" },
        { FT_TEX_MINER_REAR,  "assets/sprites/miner_rear.png",  "tex_miner_rear" },
        { FT_TEX_WALL,    "assets/sprites/wall.png",          "tex_wall" },
        { FT_TEX_BRIDGE,  "assets/sprites/bridge.png",        "tex_bridge" },
        { FT_TEX_CORNER,   "assets/sprites/belt_turn.png",     "tex_corner" },
        { FT_TEX_SPLITTER, "assets/sprites/splitter.png",      "tex_splitter" },
        { FT_TEX_BELT_END, "assets/sprites/belt_end.png", "tex_belt_end" },
        { FT_TEX_BELT,    "assets/sprites/belt_apron.png",    "tex_belt" },
    };
    for (size_t i = 0; i < sizeof(list) / sizeof(list[0]); i++) {
        uint8_t *rgba = NULL;
        uint32_t w = 0, h = 0;
        if (!load_image_file(list[i].path, &rgba, &w, &h)) {
            return 0;
        }
        if (list[i].id == FT_TEX_TERRAIN) {
            synthesize_ground_tile(rgba, w, h);
            if (!g_eng.cliff_soil) { free(rgba); return 0; }
            uint8_t *gravel = NULL;
            uint32_t gw, gh;
            if (!load_image_file("assets/sprites/river_gravel.png", &gravel, &gw, &gh)) {
                free(rgba);
                return 0;
            }
            upload_sprite_texture(FT_TEX_RIVER_GRAVEL, "tex_river_gravel", gravel, gw, gh, 1, g_eng.repeat_mip_sampler);
            dry_quarry_floor(rgba, w, h, gravel, gw, gh);
            free(gravel);
            uint8_t *canvas = compose_zone1_terrain(rgba, w, h, &w, &h);
            free(rgba);
            if (!canvas) return 0;
            rgba = canvas;
        }
        if (list[i].id == FT_TEX_MINER_REAR &&
            (w != 512 || h != 448 || !build_crusher_atlas(rgba))) {
            free(rgba);
            return 0;
        }
        if (is_structure_sprite(list[i].id)) {
            uint64_t *mask = coverage[list[i].id];
            memset(mask, 0, sizeof(coverage[0]));
            for (uint32_t y = 0; y < h; ++y)
                for (uint32_t x = 0; x < w; ++x)
                    if (rgba[(y * w + x) * 4 + 3] >= 16)
                        mask[y * 64 / h] |= UINT64_C(1) << (x * 64 / w);
        }
        int repeat = list[i].id == FT_TEX_RIVER_WATER;
        upload_sprite_texture(list[i].id, list[i].label, rgba, w, h, 1,
                              repeat ? g_eng.repeat_mip_sampler : g_eng.linear_mip_sampler);
        if (list[i].id == FT_TEX_SPLITTER) {
            reflect_splitter_deck(rgba, w, h);
            upload_sprite_texture(FT_TEX_SPLITTER_SOUTH, "tex_splitter_south", rgba, w, h, 1, g_eng.linear_mip_sampler);
        }
        if (list[i].id == FT_TEX_CLIFF || list[i].id == FT_TEX_CLIFF_JOIN) {
            g_eng.cliff_rock[list[i].id - FT_TEX_CLIFF] = rgba;
        } else {
            free(rgba);
        }
    }
    return 1;
}

static void build_font_atlas(void) {
    static const char *FONT_CANDIDATES[] = {
        "/usr/share/fonts/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/Adwaita/AdwaitaSans-Regular.ttf",
        "/usr/share/fonts/TTF/JetBrainsMonoNerdFont-Bold.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
        NULL
    };

    FT_Library ft = NULL;
    FT_Face face = NULL;
    if (FT_Init_FreeType(&ft) == 0) {
        for (int i = 0; FONT_CANDIDATES[i]; i++) {
            if (FT_New_Face(ft, FONT_CANDIDATES[i], 0, &face) == 0) break;
            face = NULL;
        }
    }

    const uint32_t aw = 512u, ah = 512u;
    const uint32_t pixel_h = 36u;
    uint8_t *rgba = (uint8_t *)calloc((size_t)aw * ah * 4u, 1);

    if (face) {
        FT_Set_Pixel_Sizes(face, 0, pixel_h);
        uint32_t pen_x = 3u, pen_y = 3u, row_h = 0u;
        float max_ascent = 26.0f;

        /* Extra Unicode symbols: 95='·' (U+00B7), 96='×' (U+00D7), 97='→' (U+2192) */
        const FT_ULong extra_cp[3] = { 0x00B7u, 0x00D7u, 0x2192u };
        for (int slot = 0; slot < 98; slot++) {
            FT_ULong cp = (slot < 95) ? (FT_ULong)(slot + 32) : extra_cp[slot - 95];
            memset(&g_eng.font_glyphs[slot], 0, sizeof(FtGlyphInfo));
            if (FT_Load_Char(face, cp, FT_LOAD_RENDER) != 0) continue;
            FT_GlyphSlot gs = face->glyph;
            uint32_t gw = gs->bitmap.width;
            uint32_t gh = gs->bitmap.rows;

            if (pen_x + gw + 4u >= aw) {
                pen_x = 3u;
                pen_y += row_h + 4u;
                row_h = 0u;
            }
            if (pen_y + gh + 4u >= ah) break;

            for (uint32_t y = 0; y < gh; y++) {
                const uint8_t *src = gs->bitmap.buffer + (size_t)y * (size_t)gs->bitmap.pitch;
                uint8_t *dst = rgba + ((size_t)(pen_y + y) * aw + pen_x) * 4u;
                for (uint32_t x = 0; x < gw; x++) {
                    float a = powf((float)src[x] / 255.0f, 0.86f);
                    dst[x * 4u + 0u] = 255;
                    dst[x * 4u + 1u] = 255;
                    dst[x * 4u + 2u] = 255;
                    dst[x * 4u + 3u] = f2u8(a);
                }
            }

            FtGlyphInfo *gi = &g_eng.font_glyphs[slot];
            gi->u0 = (float)pen_x / (float)aw;
            gi->v0 = (float)pen_y / (float)ah;
            gi->u1 = (float)(pen_x + gw) / (float)aw;
            gi->v1 = (float)(pen_y + gh) / (float)ah;
            gi->w = (float)gw;
            gi->h = (float)gh;
            gi->bx = (float)gs->bitmap_left;
            gi->by = (float)gs->bitmap_top;
            gi->adv = (float)(gs->advance.x >> 6);
            if (gi->by > max_ascent) max_ascent = gi->by;

            pen_x += gw + 4u;
            if (gh > row_h) row_h = gh;
        }

        g_eng.font_ready = 1;
        g_eng.font_base_px = (float)pixel_h;
        g_eng.font_ascent = max_ascent;
        FT_Done_Face(face);
    }
    if (ft) FT_Done_FreeType(ft);

    upload_sprite_texture(FT_TEX_FONT, "tex_font", rgba, aw, ah, 0, g_eng.clamp_linear_sampler);
    free(rgba);
}

/* =========================================================================
   Pipelines & Targets
   ========================================================================= */

static WGPURenderPipeline make_quad_pipeline(WGPUShaderModule mod, WGPUPipelineLayout pl, int additive, const char *fragment) {
    WGPUVertexAttribute attrs[3];
    memset(attrs, 0, sizeof(attrs));
    attrs[0].format = WGPUVertexFormat_Float32x2;
    attrs[0].offset = offsetof(QuadVertex, pos);
    attrs[0].shaderLocation = 0;
    attrs[1].format = WGPUVertexFormat_Float32x2;
    attrs[1].offset = offsetof(QuadVertex, uv);
    attrs[1].shaderLocation = 1;
    attrs[2].format = WGPUVertexFormat_Float32x4;
    attrs[2].offset = offsetof(QuadVertex, col);
    attrs[2].shaderLocation = 2;

    WGPUVertexBufferLayout vbl = WGPU_VERTEX_BUFFER_LAYOUT_INIT;
    vbl.arrayStride = sizeof(QuadVertex);
    vbl.stepMode = WGPUVertexStepMode_Vertex;
    vbl.attributeCount = 3;
    vbl.attributes = attrs;

    WGPUBlendState blend = WGPU_BLEND_STATE_INIT;
    if (additive) {
        blend.color.srcFactor = WGPUBlendFactor_SrcAlpha;
        blend.color.dstFactor = WGPUBlendFactor_One;
        blend.color.operation = WGPUBlendOperation_Add;
        blend.alpha.srcFactor = WGPUBlendFactor_Zero;
        blend.alpha.dstFactor = WGPUBlendFactor_One;
        blend.alpha.operation = WGPUBlendOperation_Add;
    } else {
        blend.color.srcFactor = WGPUBlendFactor_SrcAlpha;
        blend.color.dstFactor = WGPUBlendFactor_OneMinusSrcAlpha;
        blend.color.operation = WGPUBlendOperation_Add;
        blend.alpha.srcFactor = WGPUBlendFactor_One;
        blend.alpha.dstFactor = WGPUBlendFactor_OneMinusSrcAlpha;
        blend.alpha.operation = WGPUBlendOperation_Add;
    }

    WGPUColorTargetState cts = WGPU_COLOR_TARGET_STATE_INIT;
    cts.format = g_eng.color_format;
    cts.blend = &blend;
    cts.writeMask = WGPUColorWriteMask_All;

    WGPUFragmentState fs = WGPU_FRAGMENT_STATE_INIT;
    fs.module = mod;
    fs.entryPoint = sv(fragment);
    fs.targetCount = 1;
    fs.targets = &cts;

    WGPURenderPipelineDescriptor rpd = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
    rpd.label = sv(additive ? "quad_additive_pipe" : "quad_alpha_pipe");
    rpd.layout = pl;
    rpd.vertex.module = mod;
    rpd.vertex.entryPoint = sv("vs_main");
    rpd.vertex.bufferCount = 1;
    rpd.vertex.buffers = &vbl;
    rpd.primitive.topology = WGPUPrimitiveTopology_TriangleList;
    rpd.primitive.frontFace = WGPUFrontFace_CCW;
    rpd.primitive.cullMode = WGPUCullMode_None;
    rpd.multisample.count = 1;
    rpd.multisample.mask = ~0u;
    rpd.fragment = &fs;

    return wgpuDeviceCreateRenderPipeline(g_eng.device, &rpd);
}

// A zoomed-out grid or a dense factory can exceed the old fixed stream.
// Retain the high-water mark, allowing even a texture change on every quad.
static int grow_quad_stream(void) {
    if (g_eng.quad_capacity > UINT32_MAX / 12u) return 0;
    uint32_t capacity = g_eng.quad_capacity ? g_eng.quad_capacity * 2u : 16384u;
    size_t bytes = (size_t)capacity * 6 * sizeof(QuadVertex);
    QuadVertex *verts = realloc(g_eng.verts, bytes);
    if (!verts) return 0;
    g_eng.verts = verts;
    DrawBatch *batches = realloc(g_eng.batches, capacity * sizeof(DrawBatch));
    if (!batches) return 0;
    g_eng.batches = batches;

    WGPUBufferDescriptor vbd = WGPU_BUFFER_DESCRIPTOR_INIT;
    vbd.label = sv("quad_vbuf");
    vbd.usage = WGPUBufferUsage_Vertex | WGPUBufferUsage_CopyDst;
    vbd.size = bytes;
    WGPUBuffer buffer = wgpuDeviceCreateBuffer(g_eng.device, &vbd);
    if (!buffer) return 0;
    if (g_eng.vbuf) wgpuBufferRelease(g_eng.vbuf);
    g_eng.vbuf = buffer;
    g_eng.quad_capacity = capacity;
    return 1;
}

static void create_pipelines(void) {
    /* Uniform buffer */
    WGPUBufferDescriptor ubd = WGPU_BUFFER_DESCRIPTOR_INIT;
    ubd.label = sv("frame_uniforms");
    ubd.usage = WGPUBufferUsage_Uniform | WGPUBufferUsage_CopyDst;
    ubd.size = sizeof(FrameUniforms);
    g_eng.uniform_buf = wgpuDeviceCreateBuffer(g_eng.device, &ubd);

    /* Group 0: Frame Uniforms */
    WGPUBindGroupLayoutEntry fbge = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
    fbge.binding = 0;
    fbge.visibility = WGPUShaderStage_Vertex | WGPUShaderStage_Fragment;
    fbge.buffer.type = WGPUBufferBindingType_Uniform;
    WGPUBindGroupLayoutDescriptor fbgld = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
    fbgld.entryCount = 1;
    fbgld.entries = &fbge;
    g_eng.frame_bgl = wgpuDeviceCreateBindGroupLayout(g_eng.device, &fbgld);

    WGPUBindGroupEntry fbe = WGPU_BIND_GROUP_ENTRY_INIT;
    fbe.binding = 0;
    fbe.buffer = g_eng.uniform_buf;
    fbe.size = sizeof(FrameUniforms);
    WGPUBindGroupDescriptor fbgd = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    fbgd.layout = g_eng.frame_bgl;
    fbgd.entryCount = 1;
    fbgd.entries = &fbe;
    g_eng.frame_bg = wgpuDeviceCreateBindGroup(g_eng.device, &fbgd);

    /* Group 1: Texture + Sampler */
    WGPUBindGroupLayoutEntry tbge[2];
    memset(tbge, 0, sizeof(tbge));
    tbge[0].binding = 0;
    tbge[0].visibility = WGPUShaderStage_Fragment;
    tbge[0].texture.sampleType = WGPUTextureSampleType_Float;
    tbge[0].texture.viewDimension = WGPUTextureViewDimension_2D;
    tbge[1].binding = 1;
    tbge[1].visibility = WGPUShaderStage_Fragment;
    tbge[1].sampler.type = WGPUSamplerBindingType_Filtering;

    WGPUBindGroupLayoutDescriptor tbgld = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
    tbgld.entryCount = 2;
    tbgld.entries = tbge;
    g_eng.tex_bgl = wgpuDeviceCreateBindGroupLayout(g_eng.device, &tbgld);

    /* Samplers: trilinear + 4x anisotropic for world sprites, clean linear for HUD/font */
    WGPUSamplerDescriptor sd = WGPU_SAMPLER_DESCRIPTOR_INIT;
    sd.addressModeU = WGPUAddressMode_ClampToEdge;
    sd.addressModeV = WGPUAddressMode_ClampToEdge;
    sd.magFilter = WGPUFilterMode_Linear;
    sd.minFilter = WGPUFilterMode_Linear;
    sd.mipmapFilter = WGPUMipmapFilterMode_Linear;
    sd.lodMinClamp = 0.0f;
    sd.lodMaxClamp = 16.0f;
    sd.maxAnisotropy = 4;
    g_eng.linear_mip_sampler = wgpuDeviceCreateSampler(g_eng.device, &sd);

    WGPUSamplerDescriptor sd2 = WGPU_SAMPLER_DESCRIPTOR_INIT;
    sd2.addressModeU = WGPUAddressMode_ClampToEdge;
    sd2.addressModeV = WGPUAddressMode_ClampToEdge;
    sd2.magFilter = WGPUFilterMode_Linear;
    sd2.minFilter = WGPUFilterMode_Linear;
    sd2.mipmapFilter = WGPUMipmapFilterMode_Nearest;
    sd2.maxAnisotropy = 1;
    g_eng.clamp_linear_sampler = wgpuDeviceCreateSampler(g_eng.device, &sd2);

    WGPUSamplerDescriptor sd3 = WGPU_SAMPLER_DESCRIPTOR_INIT;
    sd3.addressModeU = WGPUAddressMode_Repeat;
    sd3.addressModeV = WGPUAddressMode_Repeat;
    sd3.magFilter = WGPUFilterMode_Linear;
    sd3.minFilter = WGPUFilterMode_Linear;
    sd3.mipmapFilter = WGPUMipmapFilterMode_Linear;
    sd3.lodMinClamp = 0.0f;
    sd3.lodMaxClamp = 16.0f;
    sd3.maxAnisotropy = 4;
    g_eng.repeat_mip_sampler = wgpuDeviceCreateSampler(g_eng.device, &sd3);

    /* Shader module & pipelines */
    WGPUShaderSourceWGSL wgsl = WGPU_SHADER_SOURCE_WGSL_INIT;
    wgsl.code = sv(WGSL_QUAD);
    WGPUShaderModuleDescriptor smd = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
    smd.nextInChain = &wgsl.chain;
    smd.label = sv("quad_shader");
    WGPUShaderModule mod = wgpuDeviceCreateShaderModule(g_eng.device, &smd);

    WGPUBindGroupLayout bgls[] = { g_eng.frame_bgl, g_eng.tex_bgl, g_eng.tex_bgl };
    WGPUPipelineLayoutDescriptor pld = WGPU_PIPELINE_LAYOUT_DESCRIPTOR_INIT;
    pld.bindGroupLayoutCount = 2;
    pld.bindGroupLayouts = bgls;
    WGPUPipelineLayout pl = wgpuDeviceCreatePipelineLayout(g_eng.device, &pld);

    g_eng.alpha_pipe = make_quad_pipeline(mod, pl, 0, "fs_main");
    g_eng.ground_pipe = make_quad_pipeline(mod, pl, 0, "fs_ground");
    g_eng.additive_pipe = make_quad_pipeline(mod, pl, 1, "fs_main");
    wgpuPipelineLayoutRelease(pl);

    pld.bindGroupLayoutCount = 3;
    pl = wgpuDeviceCreatePipelineLayout(g_eng.device, &pld);
    g_eng.rock_pipe = make_quad_pipeline(mod, pl, 0, "fs_rock");
    g_eng.river_pipe = make_quad_pipeline(mod, pl, 0, "fs_river");

    wgpuPipelineLayoutRelease(pl);
    wgpuShaderModuleRelease(mod);
}

static void create_size_dependent_targets(uint32_t w, uint32_t h) {
    if (g_eng.offscreen_view) { wgpuTextureViewRelease(g_eng.offscreen_view); g_eng.offscreen_view = NULL; }
    if (g_eng.offscreen_tex)  { wgpuTextureRelease(g_eng.offscreen_tex); g_eng.offscreen_tex = NULL; }
    if (g_eng.readback_buf)   { wgpuBufferRelease(g_eng.readback_buf); g_eng.readback_buf = NULL; }

    g_eng.width = w;
    g_eng.height = h;

    if (g_eng.headless) {
        WGPUTextureDescriptor cd = WGPU_TEXTURE_DESCRIPTOR_INIT;
        cd.label = sv("offscreen_color");
        cd.usage = WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_CopySrc;
        cd.dimension = WGPUTextureDimension_2D;
        cd.size = (WGPUExtent3D){ w, h, 1 };
        cd.format = g_eng.color_format;
        cd.mipLevelCount = 1;
        cd.sampleCount = 1;
        g_eng.offscreen_tex = wgpuDeviceCreateTexture(g_eng.device, &cd);
        g_eng.offscreen_view = wgpuTextureCreateView(g_eng.offscreen_tex, NULL);

        uint32_t raw_bpr = w * 4u;
        g_eng.readback_bpr = (raw_bpr + 255u) & ~255u;
        WGPUBufferDescriptor rb = WGPU_BUFFER_DESCRIPTOR_INIT;
        rb.label = sv("readback");
        rb.usage = WGPUBufferUsage_CopyDst | WGPUBufferUsage_MapRead;
        rb.size = (uint64_t)g_eng.readback_bpr * (uint64_t)h;
        g_eng.readback_buf = wgpuDeviceCreateBuffer(g_eng.device, &rb);
    } else if (g_eng.surface) {
        WGPUSurfaceConfiguration cfg = WGPU_SURFACE_CONFIGURATION_INIT;
        cfg.device = g_eng.device;
        cfg.format = g_eng.color_format;
        cfg.usage = WGPUTextureUsage_RenderAttachment;
        cfg.width = w;
        cfg.height = h;
        cfg.alphaMode = WGPUCompositeAlphaMode_Auto;
        cfg.presentMode = WGPUPresentMode_Fifo;
        wgpuSurfaceConfigure(g_eng.surface, &cfg);
    }
}

/* =========================================================================
   Init & Shutdown
   ========================================================================= */

int32_t ft_init(uint32_t width, uint32_t height, int32_t headless) {
    memset(&g_eng, 0, sizeof(g_eng));
    g_eng.width = width ? width : 1280u;
    g_eng.height = height ? height : 720u;
    g_eng.headless = headless ? 1 : 0;

    if (!g_eng.headless) {
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
            fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
            return 0;
        }
        g_eng.window = SDL_CreateWindow(
            "FactoryTower",
            (int)g_eng.width, (int)g_eng.height,
            SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY
        );
        if (!g_eng.window) {
            fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
            SDL_Quit();
            return 0;
        }
        SDL_GetMouseState(&g_eng.mouse_x, &g_eng.mouse_y);
        int pw = 0, ph = 0;
        SDL_GetWindowSizeInPixels(g_eng.window, &pw, &ph);
        if (pw > 16 && ph > 16) {
            g_eng.width = (uint32_t)pw;
            g_eng.height = (uint32_t)ph;
        }
        ft_audio_init(1);
    } else {
        ft_audio_init(0);
    }

    WGPUInstanceDescriptor id = WGPU_INSTANCE_DESCRIPTOR_INIT;
    g_eng.instance = wgpuCreateInstance(&id);
    if (!g_eng.instance) {
        fprintf(stderr, "wgpuCreateInstance failed\n");
        return 0;
    }

    if (!g_eng.headless) {
        SDL_PropertiesID props = SDL_GetWindowProperties(g_eng.window);
        void *wl_disp = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, NULL);
        void *wl_surf = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, NULL);
        if (wl_disp && wl_surf) {
            WGPUSurfaceSourceWaylandSurface ws = WGPU_SURFACE_SOURCE_WAYLAND_SURFACE_INIT;
            ws.display = wl_disp;
            ws.surface = wl_surf;
            WGPUSurfaceDescriptor sd = WGPU_SURFACE_DESCRIPTOR_INIT;
            sd.nextInChain = &ws.chain;
            g_eng.surface = wgpuInstanceCreateSurface(g_eng.instance, &sd);
        } else {
            void *x11_disp = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
            Sint64 x11_win = SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
            if (x11_disp && x11_win) {
                WGPUSurfaceSourceXlibWindow xs = WGPU_SURFACE_SOURCE_XLIB_WINDOW_INIT;
                xs.display = x11_disp;
                xs.window = (uint64_t)x11_win;
                WGPUSurfaceDescriptor sd = WGPU_SURFACE_DESCRIPTOR_INIT;
                sd.nextInChain = &xs.chain;
                g_eng.surface = wgpuInstanceCreateSurface(g_eng.instance, &sd);
            }
        }
        if (!g_eng.surface) {
            fprintf(stderr, "Failed to create WGPUSurface from SDL3 window\n");
            return 0;
        }
    }

    WGPURequestAdapterOptions aopts = WGPU_REQUEST_ADAPTER_OPTIONS_INIT;
    aopts.powerPreference = WGPUPowerPreference_HighPerformance;
    aopts.compatibleSurface = g_eng.surface;

    AdapterWait aw = { 0, NULL };
    WGPURequestAdapterCallbackInfo acb = WGPU_REQUEST_ADAPTER_CALLBACK_INFO_INIT;
    acb.mode = WGPUCallbackMode_AllowSpontaneous;
    acb.callback = on_adapter;
    acb.userdata1 = &aw;
    wgpuInstanceRequestAdapter(g_eng.instance, &aopts, acb);
    if (!aw.adapter) {
        fprintf(stderr, "No compatible wgpu adapter found\n");
        return 0;
    }
    g_eng.adapter = aw.adapter;

    WGPUDeviceDescriptor ddesc = WGPU_DEVICE_DESCRIPTOR_INIT;
    ddesc.label = sv("FactoryTower25D");
    ddesc.uncapturedErrorCallbackInfo.callback = on_uncaptured_err;

    DeviceWait dw = { 0, NULL };
    WGPURequestDeviceCallbackInfo dcb = WGPU_REQUEST_DEVICE_CALLBACK_INFO_INIT;
    dcb.mode = WGPUCallbackMode_AllowSpontaneous;
    dcb.callback = on_device;
    dcb.userdata1 = &dw;
    wgpuAdapterRequestDevice(g_eng.adapter, &ddesc, dcb);
    if (!dw.device) {
        fprintf(stderr, "Failed to create wgpu device\n");
        return 0;
    }
    g_eng.device = dw.device;
    g_eng.queue = wgpuDeviceGetQueue(g_eng.device);

    /* Prefer hardware sRGB render target so linear blending & additive glows match 1:1 */
    g_eng.color_format = WGPUTextureFormat_RGBA8UnormSrgb;
    g_eng.rt_is_srgb = 1;
    if (!g_eng.headless && g_eng.surface) {
        WGPUSurfaceCapabilities caps = WGPU_SURFACE_CAPABILITIES_INIT;
        if (wgpuSurfaceGetCapabilities(g_eng.surface, g_eng.adapter, &caps) == WGPUStatus_Success && caps.formatCount > 0) {
            g_eng.color_format = caps.formats[0];
            for (size_t i = 0; i < caps.formatCount; i++) {
                if (caps.formats[i] == WGPUTextureFormat_BGRA8UnormSrgb ||
                    caps.formats[i] == WGPUTextureFormat_RGBA8UnormSrgb) {
                    g_eng.color_format = caps.formats[i];
                    break;
                }
            }
            g_eng.rt_is_srgb = (g_eng.color_format == WGPUTextureFormat_BGRA8UnormSrgb ||
                                g_eng.color_format == WGPUTextureFormat_RGBA8UnormSrgb) ? 1 : 0;
            wgpuSurfaceCapabilitiesFreeMembers(caps);
        }
    }

    g_eng.texture_count = FT_TEX_COUNT;
    g_eng.textures = calloc(FT_TEX_COUNT, sizeof(GpuSpriteTex));
    if (!g_eng.textures) return 0;
    if (!grow_quad_stream()) return 0;

    create_pipelines();
    build_procedural_textures();
    build_font_atlas();
    if (!load_disk_sprites()) {
        fprintf(stderr, "Failed to load one or more sprites from assets/sprites/\n");
        return 0;
    }
    create_size_dependent_targets(g_eng.width, g_eng.height);

    g_eng.initialized = 1;
    return 1;
}

void ft_shutdown(void) {
    if (!g_eng.initialized) return;
    ft_audio_shutdown();

    for (int i = 0; i < g_eng.texture_count; i++) {
        if (g_eng.textures[i].bg) wgpuBindGroupRelease(g_eng.textures[i].bg);
        if (g_eng.textures[i].view) wgpuTextureViewRelease(g_eng.textures[i].view);
        if (g_eng.textures[i].tex) wgpuTextureRelease(g_eng.textures[i].tex);
    }
    free(g_eng.textures);
    free(g_eng.cliff_soil);
    free(g_eng.rock_cells);
    free(g_eng.cliff_rock[0]);
    free(g_eng.cliff_rock[1]);
    if (g_eng.vbuf) wgpuBufferRelease(g_eng.vbuf);
    if (g_eng.uniform_buf) wgpuBufferRelease(g_eng.uniform_buf);
    if (g_eng.readback_buf) wgpuBufferRelease(g_eng.readback_buf);

    if (g_eng.alpha_pipe) wgpuRenderPipelineRelease(g_eng.alpha_pipe);
    if (g_eng.ground_pipe) wgpuRenderPipelineRelease(g_eng.ground_pipe);
    if (g_eng.rock_pipe) wgpuRenderPipelineRelease(g_eng.rock_pipe);
    if (g_eng.river_pipe) wgpuRenderPipelineRelease(g_eng.river_pipe);
    if (g_eng.additive_pipe) wgpuRenderPipelineRelease(g_eng.additive_pipe);
    if (g_eng.frame_bg) wgpuBindGroupRelease(g_eng.frame_bg);
    if (g_eng.frame_bgl) wgpuBindGroupLayoutRelease(g_eng.frame_bgl);
    if (g_eng.tex_bgl) wgpuBindGroupLayoutRelease(g_eng.tex_bgl);

    if (g_eng.linear_mip_sampler) wgpuSamplerRelease(g_eng.linear_mip_sampler);
    if (g_eng.clamp_linear_sampler) wgpuSamplerRelease(g_eng.clamp_linear_sampler);
    if (g_eng.repeat_mip_sampler) wgpuSamplerRelease(g_eng.repeat_mip_sampler);
    if (g_eng.offscreen_view) wgpuTextureViewRelease(g_eng.offscreen_view);
    if (g_eng.offscreen_tex) wgpuTextureRelease(g_eng.offscreen_tex);

    if (g_eng.queue) wgpuQueueRelease(g_eng.queue);
    if (g_eng.device) wgpuDeviceRelease(g_eng.device);
    if (g_eng.adapter) wgpuAdapterRelease(g_eng.adapter);
    if (g_eng.surface) wgpuSurfaceRelease(g_eng.surface);
    if (g_eng.instance) wgpuInstanceRelease(g_eng.instance);

    free(g_eng.verts);
    free(g_eng.batches);

    if (g_eng.window) {
        SDL_DestroyWindow(g_eng.window);
        SDL_Quit();
    }
    memset(&g_eng, 0, sizeof(g_eng));
}

/* =========================================================================
   Input Polling (WASD/Arrows + Middle-Drag Pan, Left Build, Right Remove)
   ========================================================================= */

int32_t ft_poll_input(FtInput *out) {
    memset(out, 0, sizeof(*out));
    out->digit_pressed = -1;
    out->win_w = (int32_t)g_eng.width;
    out->win_h = (int32_t)g_eng.height;
    if (g_eng.headless || !g_eng.window) return 0;

    float scale_x = 1.0f, scale_y = 1.0f;
    int lw = 0, lh = 0, pw = 0, ph = 0;
    SDL_GetWindowSize(g_eng.window, &lw, &lh);
    SDL_GetWindowSizeInPixels(g_eng.window, &pw, &ph);
    if (lw > 0 && pw > 0) scale_x = (float)pw / (float)lw;
    if (lh > 0 && ph > 0) scale_y = (float)ph / (float)lh;

    /* SDL's device snapshot can already include the entire queued batch.
       Start at the last consumed event, including any drag already in progress. */
    float mx = g_eng.mouse_x, my = g_eng.mouse_y;
    SDL_MouseButtonFlags mb = g_eng.mouse_buttons;
    bool drained = true;
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
            case SDL_EVENT_QUIT:
                out->quit_requested = 1;
                break;
            case SDL_EVENT_WINDOW_RESIZED:
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: {
                int nw = 0, nh = 0;
                SDL_GetWindowSizeInPixels(g_eng.window, &nw, &nh);
                if (nw > 16 && nh > 16 && ((uint32_t)nw != g_eng.width || (uint32_t)nh != g_eng.height)) {
                    create_size_dependent_targets((uint32_t)nw, (uint32_t)nh);
                }
                break;
            }
            case SDL_EVENT_MOUSE_WHEEL:
                out->wheel_y += ev.wheel.y;
                break;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                mb = 0;
                break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP:
                mx = ev.button.x;
                my = ev.button.y;
                if (ev.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                    mb |= SDL_BUTTON_MASK(ev.button.button);
                    if (ev.button.button == SDL_BUTTON_LEFT) out->mouse_left_pressed = ev.button.clicks ? ev.button.clicks : 1;
                    if (ev.button.button == SDL_BUTTON_RIGHT) out->mouse_right_pressed = 1;
                } else {
                    mb &= ~SDL_BUTTON_MASK(ev.button.button);
                    if (ev.button.button == SDL_BUTTON_LEFT) out->mouse_left_released = 1;
                }
                break;
            case SDL_EVENT_MOUSE_MOTION:
                mx = ev.motion.x;
                my = ev.motion.y;
                mb &= ev.motion.state;
                if (mb & SDL_BUTTON_MMASK) {
                    out->pan_dx += ev.motion.xrel * scale_x;
                    out->pan_dy += ev.motion.yrel * scale_y;
                }
                break;
            case SDL_EVENT_KEY_DOWN:
                if (ev.key.scancode == SDL_SCANCODE_BACKSPACE) out->backspace_pressed = 1;
                if (!ev.key.repeat) {
                    SDL_Scancode code = ev.key.scancode;
                    if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_9) {
                        out->digit_pressed = code - SDL_SCANCODE_1 + 1;
                        if (out->digit_pressed <= 6) out->tool_pressed = out->digit_pressed;
                    } else if (code >= SDL_SCANCODE_KP_1 && code <= SDL_SCANCODE_KP_9) {
                        out->digit_pressed = code - SDL_SCANCODE_KP_1 + 1;
                    } else if (code == SDL_SCANCODE_0 || code == SDL_SCANCODE_KP_0) {
                        out->digit_pressed = 0;
                    }
                    switch (ev.key.scancode) {
                        case SDL_SCANCODE_ESCAPE: out->escape_pressed = 1; break;
                        case SDL_SCANCODE_F3: out->debug_pressed = 1; break;
                        case SDL_SCANCODE_L: out->logistics_pressed = 1; break;
                        case SDL_SCANCODE_R: out->rotate_pressed = 1; break;
                        case SDL_SCANCODE_F: out->mirror_pressed = 1; break;
                        case SDL_SCANCODE_Q: out->pick_pressed = 1; break;
                        case SDL_SCANCODE_X: out->remove_pressed = 1; break;
                        case SDL_SCANCODE_SPACE: out->pause_pressed = 1; break;
                        case SDL_SCANCODE_M: out->mute_pressed = 1; break;
                        case SDL_SCANCODE_TAB: out->tab_pressed = 1; break;
                        default: break;
                    }
                }
                break;
            default:
                break;
        }
        /* Preserve the order of rapid edits and panel transitions. SDL keeps
           later events queued until the next input step. */
        if (out->mouse_left_pressed || out->mouse_right_pressed || out->remove_pressed ||
            out->digit_pressed >= 0 || out->backspace_pressed || out->logistics_pressed ||
            out->rotate_pressed || out->mirror_pressed || out->pick_pressed ||
            out->debug_pressed || out->escape_pressed) {
            drained = false;
            break;
        }
    }

    const bool *keys = SDL_GetKeyboardState(NULL);
    if (keys) {
        out->key_w = (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) ? 1 : 0;
        out->key_s = (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) ? 1 : 0;
        out->key_a = (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) ? 1 : 0;
        out->key_d = (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) ? 1 : 0;
        out->key_zoom_in  = (keys[SDL_SCANCODE_EQUALS] || keys[SDL_SCANCODE_KP_PLUS]) ? 1 : 0;
        out->key_zoom_out = (keys[SDL_SCANCODE_MINUS]  || keys[SDL_SCANCODE_KP_MINUS]) ? 1 : 0;
    }

    /* Reconcile missed releases, but never start a gesture without its press. */
    if (drained) mb &= SDL_GetMouseState(&mx, &my);
    g_eng.mouse_x = mx;
    g_eng.mouse_y = my;
    g_eng.mouse_buttons = mb;
    out->mouse_x = mx * scale_x;
    out->mouse_y = my * scale_y;
    out->mouse_left_down  = (mb & SDL_BUTTON_LMASK) ? 1 : 0;
    out->mouse_right_down = (mb & SDL_BUTTON_RMASK) ? 1 : 0;
    out->mouse_mid_down   = (mb & SDL_BUTTON_MMASK) ? 1 : 0;
    out->win_w = (int32_t)g_eng.width;
    out->win_h = (int32_t)g_eng.height;
    return out->quit_requested ? 0 : 1;
}

/* =========================================================================
   Ordered Batched Quad Submission (World & Screen-Space)
   ========================================================================= */

void ft_begin_frame(float cam_x, float cam_y, float cam_zoom, float time_sec) {
    g_eng.cam_x = cam_x;
    g_eng.cam_y = cam_y;
    g_eng.cam_zoom = (cam_zoom > 0.05f) ? cam_zoom : 1.0f;
    g_eng.time_sec = time_sec;
    g_eng.vert_count = 0;
    g_eng.batch_count = 0;
    g_eng.frame_failed = 0;
}

static void push_quad(int32_t tex_id, int32_t blend_mode,
                      QuadVertex p0, QuadVertex p1, QuadVertex p2, QuadVertex p3) {
    if (tex_id < 0 || tex_id >= g_eng.texture_count) return;
    if (g_eng.frame_failed) return;
    if (g_eng.vert_count == g_eng.quad_capacity * 6u && !grow_quad_stream()) {
        g_eng.frame_failed = 1;
        return;
    }

    if (g_eng.batch_count > 0 &&
        g_eng.batches[g_eng.batch_count - 1].tex_id == tex_id &&
        g_eng.batches[g_eng.batch_count - 1].blend_mode == blend_mode) {
        g_eng.batches[g_eng.batch_count - 1].vert_count += 6u;
    } else {
        DrawBatch *bt = &g_eng.batches[g_eng.batch_count++];
        bt->tex_id = tex_id;
        bt->blend_mode = blend_mode;
        bt->first_vert = g_eng.vert_count;
        bt->vert_count = 6u;
    }

    QuadVertex *v = &g_eng.verts[g_eng.vert_count];
    v[0] = p0; v[1] = p1; v[2] = p2;
    v[3] = p0; v[4] = p2; v[5] = p3;
    g_eng.vert_count += 6u;
}

static void push_screen_quad_pts(
    int32_t tex_id, int32_t blend_mode,
    float x0, float y0, float x1, float y1,
    float x2, float y2, float x3, float y3,
    float u0, float v0, float u1, float v1,
    float r, float g, float b, float a
) {
    float inv_w = 2.0f / (float)g_eng.width;
    float inv_h = 2.0f / (float)g_eng.height;

    float nx0 = x0 * inv_w - 1.0f, ny0 = 1.0f - y0 * inv_h;
    float nx1 = x1 * inv_w - 1.0f, ny1 = 1.0f - y1 * inv_h;
    float nx2 = x2 * inv_w - 1.0f, ny2 = 1.0f - y2 * inv_h;
    float nx3 = x3 * inv_w - 1.0f, ny3 = 1.0f - y3 * inv_h;

    push_quad(tex_id, blend_mode,
        (QuadVertex){ {nx0, ny0}, {u0, v0}, {r, g, b, a} },
        (QuadVertex){ {nx1, ny1}, {u1, v0}, {r, g, b, a} },
        (QuadVertex){ {nx2, ny2}, {u1, v1}, {r, g, b, a} },
        (QuadVertex){ {nx3, ny3}, {u0, v1}, {r, g, b, a} });
}

static void push_centered_screen_quad(
    int32_t tex_id, int32_t blend_mode,
    float cx, float cy, float sw, float sh,
    float u0, float v0, float u1, float v1,
    float rot_rad, int32_t flip_x,
    float r, float g, float b, float a
) {
    float hw = sw * 0.5f;
    float hh = sh * 0.5f;
    if (flip_x) {
        float tmp = u0; u0 = u1; u1 = tmp;
    }
    if (fabsf(rot_rad) < 1e-4f) {
        /* Quick screen-bounds cull */
        if (cx + hw < -4.0f || cx - hw > (float)g_eng.width + 4.0f ||
            cy + hh < -4.0f || cy - hh > (float)g_eng.height + 4.0f) {
            return;
        }
        push_screen_quad_pts(
            tex_id, blend_mode,
            cx - hw, cy - hh,
            cx + hw, cy - hh,
            cx + hw, cy + hh,
            cx - hw, cy + hh,
            u0, v0, u1, v1,
            r, g, b, a
        );
    } else {
        float rad = sqrtf(hw * hw + hh * hh);
        if (cx + rad < -4.0f || cx - rad > (float)g_eng.width + 4.0f ||
            cy + rad < -4.0f || cy - rad > (float)g_eng.height + 4.0f) {
            return;
        }
        float c = cosf(rot_rad), s = sinf(rot_rad);
        float dx0 = -hw * c - (-hh) * s, dy0 = -hw * s + (-hh) * c;
        float dx1 =  hw * c - (-hh) * s, dy1 =  hw * s + (-hh) * c;
        float dx2 =  hw * c - ( hh) * s, dy2 =  hw * s + ( hh) * c;
        float dx3 = -hw * c - ( hh) * s, dy3 = -hw * s + ( hh) * c;
        push_screen_quad_pts(
            tex_id, blend_mode,
            cx + dx0, cy + dy0,
            cx + dx1, cy + dy1,
            cx + dx2, cy + dy2,
            cx + dx3, cy + dy3,
            u0, v0, u1, v1,
            r, g, b, a
        );
    }
}

void ft_draw_world_quad(
    int32_t tex_id,
    int32_t blend_mode,
    float wx, float wy,
    float w, float h,
    float u0, float v0, float u1, float v1,
    float rot_rad,
    int32_t flip_x,
    float r, float g, float b, float a
) {
    float sx = (wx - g_eng.cam_x) * g_eng.cam_zoom + (float)g_eng.width * 0.5f;
    float sy = (wy - g_eng.cam_y) * g_eng.cam_zoom + (float)g_eng.height * 0.5f;
    push_centered_screen_quad(
        tex_id, blend_mode,
        sx, sy, w * g_eng.cam_zoom, h * g_eng.cam_zoom,
        u0, v0, u1, v1,
        rot_rad, flip_x,
        r, g, b, a
    );
}

static int in_channel(int cell) {
    return cell == FT_RIVER || cell == FT_FORD;
}

static int has_channel(const uint8_t *row, int cols) {
    for (int x = 0; x < cols; ++x)
        if (in_channel(row[x])) return 1;
    return 0;
}

typedef struct {
    const uint8_t *terrain, *channel;
    int cols;
    float ford;
} RiverRow;

// The ford spans the channel. Continue its gravel a little way up both
// banks, measuring depth from either end of the crossing along the flow.
static float ford_distance(const uint8_t *cells, int cols, int rows, int y) {
    if (y < 0 || y >= rows) return -2.5f;
    int ford = memchr(cells + y * cols, FT_FORD, cols) != NULL;
    int d = 1;
    while (d <= 2 && y >= d && y + d < rows &&
           ford == (memchr(cells + (y - d) * cols, FT_FORD, cols) != NULL) &&
           ford == (memchr(cells + (y + d) * cols, FT_FORD, cols) != NULL)) ++d;
    return ford ? d - 0.5f : 0.5f - d;
}

static RiverRow river_row(const uint8_t *cells, int cols, int rows, int first, int last, int y) {
    int source = y < first ? first : y > last ? last : y;
    const uint8_t *channel = cells + source * cols;
    return (RiverRow){ y < 0 || y >= rows ? channel : cells + y * cols, channel, cols,
                       ford_distance(cells, cols, rows, y) };
}

static int river_cell(RiverRow row, int x) {
    if (x < 0 || x >= row.cols) return FT_DRY;
    return row.terrain[x] == FT_CLIFF ? row.channel[x] : row.terrain[x];
}

// Signed horizontal distance in tiles, with room for the dry scree apron.
static float bank_distance(RiverRow row, int x) {
    int wet = in_channel(river_cell(row, x));
    int d = 1;
    while (d <= 2 && wet == in_channel(river_cell(row, x - d))
                  && wet == in_channel(river_cell(row, x + d))) ++d;
    return wet ? d - 0.5f : 0.5f - d;
}

static QuadVertex river_vertex(RiverRow prev, RiverRow row, RiverRow next,
                               int x, int y, float half_w, float half_h) {
    int cell = river_cell(row, x);
    // Round one-row steps without changing which side contains a tile center.
    float bank = bank_distance(row, x);
    float curve = 0.22f * (bank_distance(prev, x) + bank_distance(next, x) - 2 * bank);
    float shore = bank + fminf(0.23f, fmaxf(-0.23f, curve));
    float soil = cell == FT_DRY_BED ||
                 (cell == FT_DRY && (river_cell(row, x - 1) == FT_DRY_BED ||
                                     river_cell(row, x + 1) == FT_DRY_BED));
    float tx = x + 0.5f, ty = y + 0.5f;
    float nx = ((tx - ty) * half_w - g_eng.cam_x) * g_eng.cam_zoom * 2 / g_eng.width;
    float ny = (g_eng.cam_y - (tx + ty) * half_h) * g_eng.cam_zoom * 2 / g_eng.height;
    return (QuadVertex){ {nx, ny}, {tx, ty}, {shore, row.ford, soil, cell == FT_RIVER} };
}

// Feather existing plateau soil across the former bed and its dry bank,
// underneath the live shore. The river pass and all sprite layers stay intact.
static QuadVertex ground_vertex(QuadVertex v, float half_w, float half_h) {
    float x = v.uv[0], y = v.uv[1];
    float u = (x - y) * half_w / 512.0f;
    float t = (x + y) * half_h / 512.0f;
    return (QuadVertex){ {v.pos[0], v.pos[1]}, {u, t}, {1, 1, 1, v.col[2]} };
}

void ft_draw_river(const uint8_t *cells, int32_t cols, int32_t rows, float half_w, float half_h) {
    if (cols <= 0 || rows <= 0) return;
    // Extend the channel through cliff margins even when a distant pocket is dry.
    int first = 0, last = rows - 1;
    while (first <= last && !has_channel(cells + first * cols, cols)) ++first;
    if (first > last) return;
    while (last > first && !has_channel(cells + last * cols, cols)) --last;

    // Invert the viewport to bound work and keep both ends off camera.
    float cx = g_eng.cam_x / half_w, cy = g_eng.cam_y / half_h;
    float radius = (g_eng.width / half_w + g_eng.height / half_h) / (4 * g_eng.cam_zoom) + 2;
    int x0 = (int)fmaxf(-3, (cy + cx) * 0.5f - radius);
    int x1 = (int)fminf(cols + 3, (cy + cx) * 0.5f + radius);
    int y0 = (int)floorf((cy - cx) * 0.5f - radius);
    int y1 = (int)ceilf((cy - cx) * 0.5f + radius);
    RiverRow prev = river_row(cells, cols, rows, first, last, y0 - 1);
    RiverRow row = river_row(cells, cols, rows, first, last, y0);
    RiverRow next = river_row(cells, cols, rows, first, last, y0 + 1);
    for (int y = y0; y < y1; ++y) {
        RiverRow after = river_row(cells, cols, rows, first, last, y + 2);
        QuadVertex a = river_vertex(prev, row, next, x0, y, half_w, half_h);
        QuadVertex b = river_vertex(row, next, after, x0, y + 1, half_w, half_h);
        for (int x = x0 + 1; x <= x1; ++x) {
            QuadVertex c = river_vertex(prev, row, next, x, y, half_w, half_h);
            QuadVertex d = river_vertex(row, next, after, x, y + 1, half_w, half_h);
            if (a.col[2] || b.col[2] || c.col[2] || d.col[2])
                push_quad(FT_TEX_GROUND_TILE, FT_BLEND_ALPHA,
                          ground_vertex(a, half_w, half_h), ground_vertex(c, half_w, half_h),
                          ground_vertex(d, half_w, half_h), ground_vertex(b, half_w, half_h));
            if (a.col[0] > -2 || b.col[0] > -2 || c.col[0] > -2 || d.col[0] > -2)
                push_quad(FT_TEX_RIVER_WATER, FT_BLEND_ALPHA, a, c, d, b);
            a = c;
            b = d;
        }
        prev = row;
        row = next;
        next = after;
    }
}

static const uint8_t *cliff_pixel(int id, float x, float y) {
    const GpuSpriteTex *tex = &g_eng.textures[FT_TEX_CLIFF + id];
    int sx = (int)clampf(x * tex->w / 600.0f, 0, tex->w - 1);
    int sy = (int)clampf(y * tex->h / 520.0f, 0, tex->h - 1);
    return g_eng.cliff_rock[id] + 4 * (sy * tex->w + sx);
}

/* Unwrap the two 600x520 outcrops along their painted strata. u is horizontal
   distance from the nearest apex, d runs from 0 at the lip to 1 at the foot. */
static const uint8_t *cliff_strata(float u, float d, int rear, int sunlit, float relief) {
    // Stagger the joins across the painted strata, preserving vertical fissures.
    float run = u * 2.65f + 36 * vnoise2d(u * 0.016f, rear, 30);
    float span = rear ? 158 : 225;
    float seam = (rear ? 95 : 35) * relief;
    int part = (int)floorf((run + seam) / span);
    float section = run - span * part;
    // Sample a different slice on each repeat of the same outcrop.
    float crop = hash2d(part, sunlit, 74);
    section += (rear ? 40 : 85 * (1 - section / span)) * (1 - crop);
    int id = part & 1;
    float x = 300 + (sunlit ? -section : section);
    float y;
    if (rear) {
        // The narrow rear rim shows the top stones, never a second wall.
        y = 76.0f - d * 66 + section * 0.53f;
    } else if (part == 0) {
        // Wrap one continuous painted buttress around the front crease.
        // In cliff.png its crown is at (270,270), with 220 px of strata
        // below and usable rock from x=75 to x=525 on the two flanks.
        float flank = u * 2.65f / span * (sunlit ? 195 : 255);
        x = 270 + (sunlit ? -flank : flank);
        y = 270 + d * 220 - flank * 0.535f;
    } else {
        // Include the stone shoulder of each adjoining slice under the
        // straight belt supports, down to the original foot of the wall.
        y = (sunlit ? 235.0f : 210.0f) + d * 238 - section * 0.53f;
    }
    return cliff_pixel(id, x, y);
}

static int rock_at(const uint8_t *cells, int cols, int rows, int x, int y) {
    return x >= 0 && x < cols && y >= 0 && y < rows && cells[y * cols + x] == FT_CLIFF;
}

// A half-tile sample is opaque only when every cell touching it is rock.
// Linear interpolation thus stays zero across all four corners of any
// buildable cell. Keep a copy because the caller rebuilds the mask each frame.
static int rock_mask(const uint8_t *cells, int cols, int rows) {
    GpuSpriteTex *mask = &g_eng.textures[FT_TEX_ROCK_FACES];
    if (mask->cols == cols && mask->rows == rows &&
        !memcmp(g_eng.rock_cells, cells, (size_t)cols * rows)) return 1;
    int w = 2 * cols + 1, h = 2 * rows + 1;
    uint8_t *copy = malloc((size_t)cols * rows);
    uint8_t *px = calloc((size_t)w * h, 4);
    if (!px || !copy) { free(px); free(copy); return 0; }
    memcpy(copy, cells, (size_t)cols * rows);
    free(g_eng.rock_cells);
    g_eng.rock_cells = copy;
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            int x = i / 2, y = j / 2;
            int x0 = (i + 1) / 2 - 1, y0 = (j + 1) / 2 - 1;
            if (rock_at(cells, cols, rows, x, y) && rock_at(cells, cols, rows, x0, y) &&
                rock_at(cells, cols, rows, x, y0) && rock_at(cells, cols, rows, x0, y0))
                px[4 * (j * w + i) + 3] = 255;
        }
    }
    if (mask->bg) wgpuBindGroupRelease(mask->bg);
    if (mask->view) wgpuTextureViewRelease(mask->view);
    if (mask->tex) wgpuTextureRelease(mask->tex);
    upload_sprite_texture(FT_TEX_ROCK_FACES, "rock_mask", px, w, h, 0, g_eng.clamp_linear_sampler);
    mask->cols = cols;
    mask->rows = rows;
    free(px);
    return 1;
}

// IDs 0..3 select the four painted outcrops.
enum { ROCK_RIDGE = -3, ROCK_RUBBLE = -2, ROCK_WALL = -1, ROCK_CORNER = 4,
       ROCK_TALUS = 5, ROCK_FRAGMENTS = 6, ROCK_CAST = 7 };

// Project a continuous wall up from the exposed x + 1 or y + 1 boundary.
// Cycle through both flanks of both paintings before reusing a silhouette.
// The signs of the crop and height select the painted flank and facing.
// Distance along the run travels with ROCK_RIDGE to clip the far end.
void ft_draw_ridge_face(int32_t x, int32_t y, int32_t length, int32_t south, float half_w, float half_h) {
    if (g_eng.frame_failed || length < 3) return;
    // In direct light use shorter sections with less overlap to keep the
    // painted sunlit shelves in proportion to the height of the face.
    int pieces = south ? (length * 2 + 2) / 3 : (length + 1) / 2;
    int first = 3 + (int)(hash2d(x, y, south ? 67 : 55) * 3.999f);
    // The bright shelf on the sheltered flank stands out in direct sun.
    // Prefer the other flank for wide crops at a sunlit run's entrance.
    if (south && (first & 3) == 1 && hash2d(x, y, 62) > 0.5f) first += 2;
    float start = 0;
    for (int j = 0; j < pieces; ++j) {
        int sx = south ? x + j : x, sy = south ? y : y + j;
        float end = j + 1 == pieces ? length :
            length * (j + 1.0f) / pieces + (south ? 0.30f : 0.65f) * (hash2d(sx, sy, 74) - 0.5f);
        int flank = (first - j) & 3;
        float crop = fmaxf(0.001f, hash2d(sx, sy, 62)) * (flank < 2 ? 1 : -1);
        QuadVertex v[4];
        for (int i = 0; i < 4; ++i) {
            float u = i == 1 || i == 2;
            float h = i >= 2 ? 1.8f : 0;
            float along = u ? end : start;
            // Raising a point by 2 * half_h is one tile back on both axes.
            float tx = x + (south ? along : 1) - h;
            float ty = y + (south ? 1 : along) - h;
            float nx = ((tx - ty) * half_w - g_eng.cam_x) * g_eng.cam_zoom * 2 / g_eng.width;
            float ny = (g_eng.cam_y - (tx + ty) * half_h) * g_eng.cam_zoom * 2 / g_eng.height;
            v[i] = (QuadVertex){ {nx, ny}, {u, south ? -h : h}, {tx, ty, crop, ROCK_RIDGE - along} };
        }
        push_quad(FT_TEX_CLIFF + (flank & 1), FT_BLEND_ROCK, v[0], v[1], v[2], v[3]);
        start = end - (south ? 0.28f : 0.42f);
    }
}

static void outcrop(int tex, float cx, float cy, float w, float h,
                    float half_w, float half_h, float light, int id) {
    if (fabsf(cx - g_eng.cam_x) > (g_eng.width / g_eng.cam_zoom + w) * 0.5f ||
        fabsf(cy - g_eng.cam_y) > (g_eng.height / g_eng.cam_zoom + h) * 0.5f) return;
    QuadVertex v[4];
    for (int i = 0; i < 4; ++i) {
        float u = i == 1 || i == 2, t = i >= 2;
        float x = cx + (u - 0.5f) * w;
        float y = cy + (t - 0.5f) * h;
        float tx = (y / half_h + x / half_w) * 0.5f;
        float ty = (y / half_h - x / half_w) * 0.5f;
        float nx = (x - g_eng.cam_x) * g_eng.cam_zoom * 2 / g_eng.width;
        float ny = (g_eng.cam_y - y) * g_eng.cam_zoom * 2 / g_eng.height;
        v[i] = (QuadVertex){ {nx, ny}, {u, t}, {tx, ty, light, id} };
    }
    push_quad(tex, FT_BLEND_ROCK, v[0], v[1], v[2], v[3]);
}

// Centre the painted buttress on the shared outer vertex of both runs.
void ft_draw_ridge_corner(int32_t x, int32_t y, float half_w, float half_h) {
    outcrop(FT_TEX_CLIFF, (x - y) * half_w, (x + y - 2) * half_h,
            2 * half_w, 4 * half_h, half_w, half_h, hash2d(x, y, 91), ROCK_CORNER);
}

// The same mask clips boulders to unbuildable ground even at one-cell steps.
static void draw_talus(const uint8_t *cells, int cols, int rows, int x, int y,
                       float cx, float cy, float half_w, float half_h) {
    for (int south = 0; south <= 1; ++south) {
        if (rock_at(cells, cols, rows, x + !south, y + south)) continue;
        float size = hash2d(x, y, 312 + south);
        if (size < 0.28f) continue;
        float along = 0.24f + 0.52f * hash2d(x, y, 314 + south);
        float w = 14 + 63 * size * size;
        float h = w * (0.49f + 0.20f * hash2d(x, y, 316 + south));
        float sx = cx + (south ? -1 : 1) * half_w * (1 - along);
        float sy = cy + half_h * along - h * 0.39f - 3;
        float light = (south ? 0.60f : 0.41f) + hash2d(x, y, 318 + south) * 0.26f;
        int loose = hash2d(x, y, 320 + south) > 0.48f;
        outcrop(loose ? FT_TEX_ALPINE_OUTCROPS : FT_TEX_ALPINE_DETAILS,
                sx, sy, w, h, half_w, half_h, south ? -light : light,
                loose ? ROCK_FRAGMENTS : ROCK_TALUS);
    }
}

// Keep only the strongest local candidate for each silhouette. A large
// angled buttress is recognizable well beyond an adjacent grid cell.
static int outcrop_variant(const uint8_t *cells, int cols, int rows, int x, int y) {
    float priority = hash2d(x, y, 199);
    if (priority < 0.78f) return -1;
    int id = (int)(hash2d(x, y, 235) * 3.999f);
    // The long diagonal red shelf is particularly conspicuous in pairs.
    int reach = id == 2 ? 6 : 3;
    for (int j = -reach; j <= reach; ++j) {
        for (int i = -reach; i <= reach; ++i) {
            if (abs(i - j) > reach || abs(i + j) > reach + 1) continue;
            if (rock_at(cells, cols, rows, x + i, y + j) &&
                hash2d(x + i, y + j, 199) > priority &&
                (int)(hash2d(x + i, y + j, 235) * 3.999f) == id) return -1;
        }
    }
    return id;
}

enum RockLayer { SHADOW, RUBBLE, WALL, CROWN, TALUS };

static void rock_layers(float half_w, float half_h, enum RockLayer first, enum RockLayer last) {
    const GpuSpriteTex *mask = &g_eng.textures[FT_TEX_ROCK_FACES];
    int cols = mask->cols, rows = mask->rows;
    const uint8_t *cells = g_eng.rock_cells;
    // Coarse diagonal cull includes the entire tallest crown (328 * .83).
    float reach_x = g_eng.width * 0.5f / g_eng.cam_zoom + 170;
    float reach_y = g_eng.height * 0.5f / g_eng.cam_zoom + 273;
    // Paint each layer back to front. The rubble fills gaps between faces,
    // so even an isolated tip reads as blocked. Only shadows reach the floor.
    for (enum RockLayer pass = first; pass <= last; ++pass) {
        for (int d = 0; d < cols + rows - 1; ++d) {
            float cy = (d + 1) * half_h;
            if (fabsf(cy - g_eng.cam_y) > reach_y) continue;
            for (int x = d >= rows ? d - rows + 1 : 0; x <= d && x < cols; ++x) {
                int y = d - x;
                float cx = (x - y) * half_w;
                if (fabsf(cx - g_eng.cam_x) > reach_x || !rock_at(cells, cols, rows, x, y)) continue;
                if (pass == TALUS) {
                    draw_talus(cells, cols, rows, x, y, cx, cy, half_w, half_h);
                    continue;
                }
                if (pass == SHADOW) {
                    ft_draw_world_quad(FT_TEX_SHADOW, FT_BLEND_ALPHA, cx + 5, cy + 10, 140, 70,
                                       0, 0, 1, 1, 0, 0, 1, 1, 1, 0.67f);
                    continue;
                }
                if (pass == RUBBLE) {
                    outcrop(FT_TEX_ALPINE_DETAILS, cx, cy + 1, 130, 73, half_w, half_h, 0.55f, ROCK_RUBBLE);
                    continue;
                }
                int back = rock_at(cells, cols, rows, x - 1, y - 1);
                float size = hash2d(x, y, 91);
                if (pass == CROWN) {
                    // A tall peak needs at least a 2x2 continuous footprint.
                    if (!back || !rock_at(cells, cols, rows, x - 1, y) || !rock_at(cells, cols, rows, x, y - 1)) continue;
                    int id = outcrop_variant(cells, cols, rows, x, y);
                    if (id < 0) continue;
                    int deep = rock_at(cells, cols, rows, x - 2, y - 2);
                    float w = 179 + (69 + 80 * deep) * size;
                    float h = w * (0.61f + hash2d(x, y, 113) * 0.22f);
                    float sy = cy + 17 - 0.41f * h;
                    float light = 0.67f + hash2d(x, y, 132) * 0.24f;
                    outcrop(FT_TEX_ALPINE_OUTCROPS, cx, sy, w, h, half_w, half_h, light, id);
                    continue;
                }
                int ahead = rock_at(cells, cols, rows, x + 1, y + 1);
                if (back && ahead && size < 0.35f) continue;
                float sx = cx + (hash2d(x, y, 33) - 0.5f) * 34;
                float w = 93 + size * 68 + 42 * back + 3 * ahead;
                float h = w * (0.44f + 0.18f * hash2d(x, y, 55) + 0.21f * back);
                float sy = cy + 26 - 0.5f * h + 21 * (hash2d(x, y, 13) - 0.5f);
                float light = 0.92f + hash2d(x, y, 41) * 0.43f;
                outcrop(FT_TEX_CLIFF + (hash2d(x, y, 73) > 0.5f), sx, sy, w, h, half_w, half_h, light, ROCK_WALL);
            }
        }
    }
}

void ft_draw_rock_faces(const uint8_t *cells, int32_t cols, int32_t rows, float half_w, float half_h) {
    if (cols <= 0 || rows <= 0) return;
    if (!rock_mask(cells, cols, rows)) {
        g_eng.frame_failed = 1;
        return;
    }
    outcrop(FT_TEX_WHITE, g_eng.cam_x, g_eng.cam_y, g_eng.width / g_eng.cam_zoom,
            g_eng.height / g_eng.cam_zoom, half_w, half_h, 1, ROCK_CAST);
    rock_layers(half_w, half_h, SHADOW, CROWN);
}

// Draw after the faces so low boulders can overlap the rock they broke from.
void ft_draw_talus(float half_w, float half_h) {
    if (!g_eng.frame_failed) rock_layers(half_w, half_h, TALUS, TALUS);
}

// The broken shelf and loose stones in the lower left of each painting.
// Position the crops under their corresponding fissures in cliff_strata.
// Keep the original bottom silhouettes, merging only the tops and sides.
static void cliff_scree(uint8_t *px, int w, int h, int scale, int i, float dx,
                        float base, float room, float floor_y) {
    static const struct {
        float center, width, inset;
        int source;
        float crop, span, light;
    } piles[] = {
        { -24, 61,  1, 1, 167,  110, 1.06f },
        { -70, 43,  3, 0, 111,   97, 1.03f },
        {-100, 19,  1, 1, 139,   60, 1.04f },
        {-183, 74,  7, 1, 122,  178, 0.98f },
        {-220, 21,  3, 0, 115,   73, 1.08f },
        {-261, 32,  3, 1, 118,  109, 1.01f },
        {  16, 43,  1, 0, 104,  -81, 0.90f },
        {  63, 39,  3, 1,  83, -102, 0.74f },
        {  95, 29,  8, 1, 157,  -88, 0.75f },
    };
    float fade = smoothstepf(12, 46, room);
    if (!fade) return;
    for (size_t n = 0; n < sizeof(piles) / sizeof(piles[0]); ++n) {
        float u = (dx - piles[n].center) / piles[n].width;
        if (fabsf(u) >= 0.5f) continue;
        float sx = piles[n].crop + u * piles[n].span;
        float sy = piles[n].source ? 384 + sx * 0.46f : 351 + sx * 0.51f;
        float size = scale * piles[n].width / fabsf(piles[n].span);
        float bottom = base - scale * piles[n].inset;
        for (int j = (int)(bottom - 60 * size); j < bottom + 15 * size; ++j) {
            float rise = (bottom - j) / size;
            const uint8_t *rock = cliff_pixel(piles[n].source, sx, sy - rise);
            float alpha = rock[3] / 255.0f * smoothstepf(0.5f, 0.35f, fabsf(u))
                        * smoothstepf(60, 34, rise) * fade;
            // Keep the entire rock on the blocked slope, even at narrow tips.
            alpha *= smoothstepf(0, 6, room + (j - base) / scale)
                   * smoothstepf(0, 2, (floor_y - j) / scale);
            float k = piles[n].light * (0.50f + 0.50f * smoothstepf(-4, 17, rise)) / 255;
            set_px_blend(px, w, h, i, j, k * rock[0], k * rock[1], k * rock[2], alpha);
        }
    }
}

/* The lifted top compresses the rear and stretches the front, while the
   outside of the blocked border stays fixed. Cache the result at up to 2x. */
static int cliff_texture(int cols, int rows, int border, float half_w, float half_h,
                         float rear_height, float front_height) {
    for (int i = FT_TEX_COUNT; i < g_eng.texture_count; ++i) {
        const GpuSpriteTex *t = &g_eng.textures[i];
        if (t->cols == cols && t->rows == rows && t->border == border &&
            t->half_w == half_w && t->half_h == half_h &&
            t->rear_height == rear_height && t->front_height == front_height) return i;
    }
    int length = cols + rows + 4 * border;
    // Limit the backing texture for large rectangles without changing their footprint.
    int scale = length <= 24 ? 2 : 1;
    int w = (int)(half_w * length * scale), h = (int)(half_h * length * scale);
    uint8_t *px = calloc((size_t)w * h, 4);
    if (!px) return -1;
    float reach = 2 * half_h * border;
    float lift = front_height - reach;
    for (int i = 0; i < w; ++i) {
        float x = (i + 0.5f) / scale - (rows + 2 * border) * half_w;
        float dx = x - (cols - rows) * half_w;
        float back = fabsf(x) * half_h / half_w;
        float front = (cols + rows) * half_h - fabsf(dx) * half_h / half_w;
        // Round the point and erode the foot independently of the lip.
        // One ground level per column avoids detached slivers of rock.
        float rounding = (hypotf(dx, 21) - fabsf(dx)) * half_h / half_w;
        float notch = 9 + rounding + 16 * (vnoise2d(dx * 0.045f, 0, 186) - 0.5f)
                    + 17 * (fbm2d(dx * 0.10f, 0, 214) - 0.47f);
        float room = front + 2 * reach - back;
        // Tuck both ends under the compressed rear rim.
        float toe = front + reach - (8 + (fmaxf(2, notch) - 8) * smoothstepf(12, 42, room));
        for (int j = 0; j < h; ++j) {
            float y = (j + 0.5f) / scale - reach;
            // Invert y = y0 - lift * (1 - d / reach). Take the larger
            // fraction even where the side wedges have front < back.
            float rear_t = (back - lift - y) / rear_height;
            float front_t = (y + lift - front) / front_height;
            float t = fmaxf(0, fmaxf(rear_t, front_t));
            if (t >= 1) continue;
            float y0 = y + lift * (1 - t);
            float d = fmaxf(back - y0, y0 - front);
            uint8_t *p = px + 4 * (j * w + i);
            int soil_y = (int)((y0 + reach) * scale);
            const uint8_t *soil = g_eng.cliff_soil + 4 * ((soil_y % 512) * 512 + i % 512);
            if (d < -14.0f * border) {
                memcpy(p, soil, 4);
                continue;
            }
            float relief = fbm2d(x * 0.07f, y * 0.09f, 214u) - 0.47f;
            int rear = back - y0 > y0 - front + 35.0f * relief;
            float u = rear ? x : dx;
            int sunlit = rear ? u > relief * 55.0f : u < 0;
            float depth = d / border;
            // Start the stone at the actual lip. The painted crown supports
            // the belt feet without extending the dirt surface over the rim.
            const uint8_t *rock = cliff_strata(fabsf(u), d / reach, rear, sunlit, relief);
            float edge = reach - d;
            float blend, light;
            float alpha = smoothstepf(-0.5f, 0.5f, toe - y);
            if (rear) {
                blend = smoothstepf(-5, 15, depth + 18 * relief);
                light = 1.05f - 0.25f * smoothstepf(31, 60, depth + 31 * relief);
                float inset = clampf(2.5f + 38 * relief, 0, 9);
                float fade = 1.0f - 0.6f * smoothstepf(0, reach, back - front);
                alpha *= smoothstepf(inset * fade, (inset + 4) * fade, edge);
            } else {
                blend = smoothstepf(-7, -1, depth + 9 * relief);
                light = 0.50f + 0.50f * smoothstepf(0, 10, toe - y - 14 * relief);
            }
            p[3] = f2u8(alpha);
            blend *= rock[3] / 255.0f;
            for (int k = 0; k < 3; ++k)
                p[k] = (uint8_t)fminf(255, soil[k] * (1 - blend) + light * rock[k] * blend);
        }
        float floor_y = (front + 2 * reach) * scale;
        cliff_scree(px, w, h, scale, i, dx, floor_y - rounding * scale, room - rounding, floor_y);
    }
    // Project the finished silhouette down and right. Work backwards to
    // sample only the original rock, never a previously cast shadow.
    for (int i = w - 1; i >= 0; --i) {
        float dx = (i + 0.5f) / scale - (cols + 2 * border) * half_w;
        int bottom = h - (int)(fabsf(dx) * half_h / half_w * scale);
        for (int j = (int)fminf(h - 1, bottom + 9 * scale);
             j >= 8 * scale && j > bottom - 36 * scale; --j) {
            uint8_t *p = px + 4 * (j * w + i);
            if (p[3] == 255) continue;
            float shadow = 0;
            for (int n = 1; n <= 8; ++n) {
                int off = n * scale;
                if (i >= off / 2)
                    shadow += p[3 - 4 * (off * w + off / 2)] * (9 - n) / 37.0f;
            }
            if (shadow <= 0) continue;
            float alpha = p[3] + shadow * (1 - p[3] / 255.0f);
            for (int k = 0; k < 3; ++k)
                p[k] = (uint8_t)(24 + (p[k] - 24) * p[3] / alpha);
            p[3] = (uint8_t)alpha;
        }
    }
    int id = g_eng.texture_count;
    GpuSpriteTex *textures = realloc(g_eng.textures, (id + 1) * sizeof(GpuSpriteTex));
    if (!textures) { free(px); return -1; }
    g_eng.textures = textures;
    ++g_eng.texture_count;
    upload_sprite_texture(id, "cliff_terrain", px, w, h, 1, g_eng.linear_mip_sampler);
    free(px);
    textures[id].cols = cols;
    textures[id].rows = rows;
    textures[id].border = border;
    textures[id].half_w = half_w;
    textures[id].half_h = half_h;
    textures[id].rear_height = rear_height;
    textures[id].front_height = front_height;
    return id;
}

void ft_draw_cliff_terrain(float origin_x, float origin_y, int32_t cols, int32_t rows, int32_t border,
                           float half_w, float half_h, float rear_height, float front_height) {
    if (cols <= 0 || rows <= 0 || border <= 0 || !(half_w >= 1 && half_h >= 1) ||
        !(rear_height > 0 && front_height >= rear_height && front_height + rear_height == 4 * half_h * border) ||
        (int64_t)cols + rows + 4LL * border > 8192 / fmaxf(half_w, half_h) || !g_eng.cliff_soil) return;
    int tex = cliff_texture(cols, rows, border, half_w, half_h, rear_height, front_height);
    if (tex < 0) return;
    int length = cols + rows + 4 * border;
    ft_draw_world_quad(tex, FT_BLEND_ALPHA,
        origin_x + (cols - rows) * half_w * 0.5f, origin_y + (cols + rows) * half_h * 0.5f,
        half_w * length, half_h * length,
        0, 0, 1, 1, 0, 0, 1, 1, 1, 1);
}

void ft_hud_sprite(
    int32_t tex_id,
    int32_t blend_mode,
    float x, float y,
    float w, float h,
    float rot_rad,
    int32_t flip_x,
    float r, float g, float b, float a
) {
    push_centered_screen_quad(
        tex_id, blend_mode,
        x + w * 0.5f, y + h * 0.5f, w, h,
        0.0f, 0.0f, 1.0f, 1.0f,
        rot_rad, flip_x,
        r, g, b, a
    );
}

void ft_hud_rect(float x, float y, float w, float h, float r, float g, float b, float a) {
    push_screen_quad_pts(
        FT_TEX_WHITE, FT_BLEND_ALPHA,
        x, y, x + w, y, x + w, y + h, x, y + h,
        0.0f, 0.0f, 1.0f, 1.0f,
        r, g, b, a
    );
}

void ft_hud_line(float x0, float y0, float x1, float y1, float thickness, float r, float g, float b, float a) {
    float dx = x1 - x0;
    float dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 0.5f) return;
    float nx = -dy / len * (thickness * 0.5f);
    float ny =  dx / len * (thickness * 0.5f);
    push_screen_quad_pts(
        FT_TEX_WHITE, FT_BLEND_ALPHA,
        x0 + nx, y0 + ny,
        x1 + nx, y1 + ny,
        x1 - nx, y1 - ny,
        x0 - nx, y0 - ny,
        0.0f, 0.0f, 1.0f, 1.0f,
        r, g, b, a
    );
}

static uint32_t decode_utf8_next(const char **pp) {
    const unsigned char *s = (const unsigned char *)(*pp);
    unsigned char c = s[0];
    if (c < 0x80u) {
        *pp += 1;
        return (uint32_t)c;
    } else if ((c & 0xE0u) == 0xC0u && s[1]) {
        uint32_t cp = ((uint32_t)(c & 0x1Fu) << 6) | (uint32_t)(s[1] & 0x3Fu);
        *pp += 2;
        return cp;
    } else if ((c & 0xF0u) == 0xE0u && s[1] && s[2]) {
        uint32_t cp = ((uint32_t)(c & 0x0Fu) << 12) | ((uint32_t)(s[1] & 0x3Fu) << 6) | (uint32_t)(s[2] & 0x3Fu);
        *pp += 3;
        return cp;
    } else if ((c & 0xF8u) == 0xF0u && s[1] && s[2] && s[3]) {
        uint32_t cp = ((uint32_t)(c & 0x07u) << 18) | ((uint32_t)(s[1] & 0x3Fu) << 12) |
                      ((uint32_t)(s[2] & 0x3Fu) << 6) | (uint32_t)(s[3] & 0x3Fu);
        *pp += 4;
        return cp;
    }
    *pp += 1;
    return '?';
}

static int glyph_slot_for_cp(uint32_t cp) {
    if (cp >= 32u && cp <= 126u) return (int)(cp - 32u);
    if (cp == 0x00B7u) return 95; /* middot */
    if (cp == 0x00D7u) return 96; /* times */
    if (cp == 0x2192u) return 97; /* right arrow */
    return '?' - 32;
}

void ft_hud_text(float x, float y, float px_size, float r, float g, float b, float a, const char *text) {
    if (!text || !g_eng.font_ready) return;
    float sc = px_size / g_eng.font_base_px;
    float pen_x = floorf(x);
    float base_y = floorf(y + g_eng.font_ascent * sc);
    const char *p = text;
    while (*p) {
        uint32_t cp = decode_utf8_next(&p);
        if (cp == '\n') {
            pen_x = floorf(x);
            base_y += floorf(px_size * 1.25f);
            continue;
        }
        int slot = glyph_slot_for_cp(cp);
        const FtGlyphInfo *gi = &g_eng.font_glyphs[slot];
        if (gi->w > 0.0f && gi->h > 0.0f) {
            float gx0 = pen_x + gi->bx * sc;
            float gy0 = base_y - gi->by * sc;
            float gx1 = gx0 + gi->w * sc;
            float gy1 = gy0 + gi->h * sc;
            push_screen_quad_pts(
                FT_TEX_FONT, FT_BLEND_ALPHA,
                gx0, gy0, gx1, gy0, gx1, gy1, gx0, gy1,
                gi->u0, gi->v0, gi->u1, gi->v1,
                r, g, b, a
            );
        }
        pen_x += gi->adv * sc;
    }
}

float ft_hud_text_width(float px_size, const char *text) {
    if (!text || !g_eng.font_ready) return 0.0f;
    float sc = px_size / g_eng.font_base_px;
    float w = 0.0f;
    const char *p = text;
    while (*p) {
        uint32_t cp = decode_utf8_next(&p);
        w += g_eng.font_glyphs[glyph_slot_for_cp(cp)].adv * sc;
    }
    return w;
}

/* =========================================================================
   Frame Execution & Headless Readback
   ========================================================================= */

int32_t ft_render_frame(void) {
    if (!g_eng.initialized || g_eng.frame_failed) return 0;

    FrameUniforms fu = { g_eng.rt_is_srgb ? 0.0f : 1.0f, g_eng.time_sec, 0.0f, 0.0f };
    wgpuQueueWriteBuffer(g_eng.queue, g_eng.uniform_buf, 0, &fu, sizeof(fu));
    if (g_eng.vert_count > 0) {
        wgpuQueueWriteBuffer(g_eng.queue, g_eng.vbuf, 0, g_eng.verts, (size_t)g_eng.vert_count * sizeof(QuadVertex));
    }

    WGPUTextureView target_view = NULL;
    WGPUSurfaceTexture surf_tex;
    memset(&surf_tex, 0, sizeof(surf_tex));
    int release_surf_view = 0;

    if (g_eng.headless) {
        target_view = g_eng.offscreen_view;
    } else {
        wgpuSurfaceGetCurrentTexture(g_eng.surface, &surf_tex);
        if (surf_tex.status != WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal &&
            surf_tex.status != WGPUSurfaceGetCurrentTextureStatus_SuccessSuboptimal) {
            if (surf_tex.status == WGPUSurfaceGetCurrentTextureStatus_Outdated ||
                surf_tex.status == WGPUSurfaceGetCurrentTextureStatus_Lost) {
                create_size_dependent_targets(g_eng.width, g_eng.height);
            }
            return 1;
        }
        target_view = wgpuTextureCreateView(surf_tex.texture, NULL);
        release_surf_view = 1;
    }

    WGPUCommandEncoder enc = wgpuDeviceCreateCommandEncoder(g_eng.device, NULL);

    WGPURenderPassColorAttachment ca = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
    ca.view = target_view;
    ca.loadOp = WGPULoadOp_Clear;
    ca.storeOp = WGPUStoreOp_Store;
    /* Deep earthy alpine canyon floor outside map bounds (linear equivalents) */
    ca.clearValue = (WGPUColor){ 0.015, 0.012, 0.009, 1.0 };

    WGPURenderPassDescriptor rpd = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
    rpd.label = sv("main_25d_pass");
    rpd.colorAttachmentCount = 1;
    rpd.colorAttachments = &ca;

    WGPURenderPassEncoder rp = wgpuCommandEncoderBeginRenderPass(enc, &rpd);
    wgpuRenderPassEncoderSetBindGroup(rp, 0, g_eng.frame_bg, 0, NULL);
    wgpuRenderPassEncoderSetVertexBuffer(rp, 0, g_eng.vbuf, 0, WGPU_WHOLE_SIZE);

    WGPURenderPipeline cur_pipe = NULL;
    int32_t cur_tex = -1;
    for (uint32_t i = 0; i < g_eng.batch_count; i++) {
        const DrawBatch *bt = &g_eng.batches[i];
        WGPURenderPipeline pipe = bt->tex_id == FT_TEX_RIVER_WATER ? g_eng.river_pipe :
                                  bt->tex_id == FT_TEX_ALPINE_GROUND ? g_eng.ground_pipe :
                                  bt->blend_mode == FT_BLEND_ROCK ? g_eng.rock_pipe :
                                  bt->blend_mode == FT_BLEND_ADDITIVE ? g_eng.additive_pipe : g_eng.alpha_pipe;
        if (pipe != cur_pipe) {
            cur_pipe = pipe;
            wgpuRenderPassEncoderSetPipeline(rp, pipe);
            if (pipe == g_eng.rock_pipe)
                wgpuRenderPassEncoderSetBindGroup(rp, 2, g_eng.textures[FT_TEX_ROCK_FACES].bg, 0, NULL);
            else if (pipe == g_eng.river_pipe)
                wgpuRenderPassEncoderSetBindGroup(rp, 2, g_eng.textures[FT_TEX_RIVER_GRAVEL].bg, 0, NULL);
        }
        if (bt->tex_id != cur_tex) {
            cur_tex = bt->tex_id;
            wgpuRenderPassEncoderSetBindGroup(rp, 1, g_eng.textures[cur_tex].bg, 0, NULL);
        }
        wgpuRenderPassEncoderDraw(rp, bt->vert_count, 1, bt->first_vert, 0);
    }

    wgpuRenderPassEncoderEnd(rp);
    wgpuRenderPassEncoderRelease(rp);

    if (g_eng.headless) {
        WGPUTexelCopyTextureInfo src = WGPU_TEXEL_COPY_TEXTURE_INFO_INIT;
        src.texture = g_eng.offscreen_tex;
        WGPUTexelCopyBufferInfo dst = WGPU_TEXEL_COPY_BUFFER_INFO_INIT;
        dst.buffer = g_eng.readback_buf;
        dst.layout.bytesPerRow = g_eng.readback_bpr;
        dst.layout.rowsPerImage = g_eng.height;
        WGPUExtent3D ext = { g_eng.width, g_eng.height, 1 };
        wgpuCommandEncoderCopyTextureToBuffer(enc, &src, &dst, &ext);
    }

    WGPUCommandBuffer cmd = wgpuCommandEncoderFinish(enc, NULL);
    wgpuQueueSubmit(g_eng.queue, 1, &cmd);
    wgpuCommandBufferRelease(cmd);
    wgpuCommandEncoderRelease(enc);

    if (!g_eng.headless) {
        wgpuSurfacePresent(g_eng.surface);
        if (release_surf_view) wgpuTextureViewRelease(target_view);
        if (surf_tex.texture) wgpuTextureRelease(surf_tex.texture);
    } else {
        wgpuDevicePoll(g_eng.device, WGPU_TRUE, NULL);
    }
    return 1;
}

int32_t ft_readback_rgba(uint8_t *out_buf, uint32_t buf_len) {
    if (!g_eng.initialized || !g_eng.headless || !out_buf) return 0;
    uint32_t need = g_eng.width * g_eng.height * 4u;
    if (buf_len < need) return 0;

    MapWait mw = { 0, WGPUMapAsyncStatus_Error };
    WGPUBufferMapCallbackInfo cb = WGPU_BUFFER_MAP_CALLBACK_INFO_INIT;
    cb.mode = WGPUCallbackMode_AllowSpontaneous;
    cb.callback = on_buf_map;
    cb.userdata1 = &mw;

    uint64_t map_size = (uint64_t)g_eng.readback_bpr * (uint64_t)g_eng.height;
    wgpuBufferMapAsync(g_eng.readback_buf, WGPUMapMode_Read, 0, map_size, cb);
    while (!mw.done) {
        wgpuDevicePoll(g_eng.device, WGPU_TRUE, NULL);
    }
    if (mw.status != WGPUMapAsyncStatus_Success) return 0;

    const uint8_t *mapped = (const uint8_t *)wgpuBufferGetConstMappedRange(g_eng.readback_buf, 0, map_size);
    if (!mapped) {
        wgpuBufferUnmap(g_eng.readback_buf);
        return 0;
    }

    uint32_t row_bytes = g_eng.width * 4u;
    for (uint32_t y = 0; y < g_eng.height; y++) {
        memcpy(out_buf + (size_t)y * row_bytes, mapped + (size_t)y * g_eng.readback_bpr, row_bytes);
    }
    wgpuBufferUnmap(g_eng.readback_buf);
    return (int32_t)need;
}

int32_t ft_write_png_rgba(const char *path, const uint8_t *rgba, uint32_t w, uint32_t h) {
    if (!path || !rgba || w == 0 || h == 0) return 0;
    FILE *fp = fopen(path, "wb");
    if (!fp) return 0;

    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png) { fclose(fp); return 0; }
    png_infop info = png_create_info_struct(png);
    if (!info) { png_destroy_write_struct(&png, NULL); fclose(fp); return 0; }

    png_bytep *rows = (png_bytep *)malloc((size_t)h * sizeof(png_bytep));
    if (!rows) { png_destroy_write_struct(&png, &info); fclose(fp); return 0; }

    if (setjmp(png_jmpbuf(png))) {
        free(rows);
        png_destroy_write_struct(&png, &info);
        fclose(fp);
        return 0;
    }

    png_init_io(png, fp);
    png_set_compression_level(png, 1);
    png_set_filter(png, 0, PNG_FILTER_SUB);
    png_set_IHDR(
        png, info, w, h, 8,
        PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE,
        PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT
    );
    png_write_info(png, info);

    for (uint32_t y = 0; y < h; y++) {
        rows[y] = (png_bytep)(rgba + (size_t)y * (size_t)w * 4u);
    }
    png_write_image(png, rows);
    png_write_end(png, NULL);

    free(rows);
    png_destroy_write_struct(&png, &info);
    fclose(fp);
    return 1;
}

uint64_t ft_now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

void ft_sleep_ms(uint32_t ms) {
    if (!g_eng.headless) {
        SDL_Delay(ms);
    } else {
        struct timespec ts;
        ts.tv_sec = ms / 1000u;
        ts.tv_nsec = (long)(ms % 1000u) * 1000000l;
        nanosleep(&ts, NULL);
    }
}
