#ifndef FT_GPU25D_H
#define FT_GPU25D_H

#include <stdint.h>

enum {
    FT_TEX_WHITE       = 0,
    FT_TEX_TERRAIN     = 1,
    FT_TEX_CORE        = 2,
    FT_TEX_SMELTER     = 3,
    FT_TEX_MINER       = 4,
    FT_TEX_WALL        = 5,
    FT_TEX_BRIDGE      = 6,
    FT_TEX_BELT        = 7,
    FT_TEX_SHADOW      = 8,
    FT_TEX_GLOW        = 9,
    FT_TEX_SMOKE       = 10,
    FT_TEX_ITEM_ORE    = 11,
    FT_TEX_ITEM_PLATE  = 12,
    FT_TEX_ITEM_COAL   = 13,
    FT_TEX_SPLITTER    = 14,
    FT_TEX_CORNER      = 15,
    FT_TEX_ARROW       = 16,
    FT_TEX_ISO_DIAMOND = 17,
    FT_TEX_ORE_VEIN    = 18,
    FT_TEX_BOLT_ICON   = 19,
    FT_TEX_FONT        = 20,
    FT_TEX_GROUND_TILE = 21,
    FT_TEX_SPLITTER_SOUTH = 22,
    FT_TEX_CLIFF       = 23,
    FT_TEX_CLIFF_JOIN  = 24,
    FT_TEX_RIVER_WATER = 25,
    FT_TEX_RIVER_GRAVEL = 26,
    FT_TEX_ROCK_FACES  = 27,
    FT_TEX_ALPINE_GROUND = 28, /* World-unit UVs, offset once per seed */
    FT_TEX_ALPINE_DETAILS = 29,
    FT_TEX_ALPINE_OUTCROPS = 30,
    FT_TEX_CORE_BAYS   = 31,
    FT_TEX_MINER_REAR  = 32,
    FT_TEX_MINER_INNER = 33,
    FT_TEX_MINER_OUTER = 34,
    FT_TEX_SMELTER_INNER = 35,
    FT_TEX_SMELTER_OUTER = 36,
    FT_TEX_DRUMS       = 37,
    FT_TEX_BELT_END    = 38,
    FT_TEX_PRESS_INNER = 39,
    FT_TEX_PRESS_OUTER = 40,
    FT_TEX_ITEM_SHELL  = 41,
    FT_TEX_COUNT       = 42
};

enum {
    FT_BLEND_ALPHA    = 0,
    FT_BLEND_ADDITIVE = 1,
    FT_BLEND_ROCK     = 2
};

typedef struct FtInput {
    int32_t win_w;
    int32_t win_h;
    float mouse_x;
    float mouse_y;
    float wheel_y;
    float pan_dx;
    float pan_dy;

    /* Continuous held keys/buttons */
    int32_t key_w;
    int32_t key_a;
    int32_t key_s;
    int32_t key_d;
    int32_t key_zoom_in;
    int32_t key_zoom_out;

    int32_t mouse_left_down;
    int32_t mouse_right_down;
    int32_t mouse_mid_down;

    /* Edge-triggered actions this poll */
    int32_t mouse_left_pressed; /* 0 = none, otherwise SDL click count */
    int32_t mouse_left_released;
    int32_t mouse_right_pressed;

    int32_t tool_pressed;        /* 0 = none, 1..6 = tool slot */
    int32_t logistics_pressed;
    int32_t rotate_pressed;
    int32_t mirror_pressed;
    int32_t pick_pressed;
    int32_t remove_pressed;
    int32_t pause_pressed;
    int32_t mute_pressed;
    int32_t tab_pressed;
    int32_t debug_pressed;
    int32_t escape_pressed;
    int32_t digit_pressed;       /* -1 = none, 0..9 = decimal digit */
    int32_t backspace_pressed;
    int32_t quit_requested;
} FtInput;

int32_t  ft_init(uint32_t width, uint32_t height, int32_t headless);
void     ft_shutdown(void);
int32_t  ft_poll_input(FtInput *out);

void     ft_begin_frame(float cam_x, float cam_y, float cam_zoom, float time_sec);

/* Row-major simulation terrain, one byte per cell. */
enum { FT_DRY, FT_RIVER, FT_FORD, FT_CLIFF, FT_PLATEAU, FT_DRY_BED };
void     ft_draw_river(const uint8_t *terrain, int32_t cols, int32_t rows, float half_w, float half_h);
void     ft_draw_rock_faces(const uint8_t *terrain, int32_t cols, int32_t rows, float half_w, float half_h);

/* Draw after ft_draw_rock_faces has bound the matching terrain mask. */
void     ft_draw_ridge_corner(int32_t x, int32_t y, float half_w, float half_h);
void     ft_draw_ridge_face(int32_t x, int32_t y, int32_t length, int32_t south, float half_w, float half_h);
void     ft_draw_talus(float half_w, float half_h);

/* Ground origin and projected rim heights from the same surface used for picking. */
void     ft_draw_cliff_terrain(float origin_x, float origin_y, int32_t cols, int32_t rows, int32_t border,
                               float half_w, float half_h, float rear_height, float front_height);

/* Test a diamond in normalized, unflipped sprite coordinates. */
int32_t ft_sprite_overlap(int32_t tex, float x, float y, float rx, float ry);

/* World-space sprite quad centered at (wx, wy), size (w, h), optional rotation & horizontal flip */
void     ft_draw_world_quad(
    int32_t tex_id,
    int32_t blend_mode,
    float wx, float wy,
    float w, float h,
    float u0, float v0, float u1, float v1,
    float rot_rad,
    int32_t flip_x,
    float r, float g, float b, float a
);

/* Screen-space HUD textured quad (top-left x, y, width w, height h) */
void     ft_hud_sprite(
    int32_t tex_id,
    int32_t blend_mode,
    float x, float y,
    float w, float h,
    float rot_rad,
    int32_t flip_x,
    float r, float g, float b, float a
);

/* Screen-space flat colored rectangle */
void     ft_hud_rect(float x, float y, float w, float h, float r, float g, float b, float a);

/* Screen-space line segment (e.g. leader line for hover inspector popup) */
void     ft_hud_line(float x0, float y0, float x1, float y1, float thickness, float r, float g, float b, float a);

/* Anti-aliased FreeType HUD text */
void     ft_hud_text(float x, float y, float px_size, float r, float g, float b, float a, const char *text);
float    ft_hud_text_width(float px_size, const char *text);

int32_t  ft_render_frame(void);
int32_t  ft_readback_rgba(uint8_t *out_buf, uint32_t buf_len);
int32_t  ft_write_png_rgba(const char *path, const uint8_t *rgba, uint32_t w, uint32_t h);

uint64_t ft_now_ns(void);
void     ft_sleep_ms(uint32_t ms);

#endif
