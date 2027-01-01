#!/usr/bin/env bash
# Exercise the real event poller with a queued dock click and a device
# snapshot that has already advanced to the last motion in that batch.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/factorytower-input.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
clang -Iapp -I/usr/local/include -I/usr/include/freetype2 -I/usr/include/libpng16 \
    -ffunction-sections -fdata-sections -Wl,--gc-sections -x c - -o "$tmp/check" \
    -L/usr/local/lib -Wl,-rpath,/usr/local/lib -lwgpu_native -lSDL3 -lfreetype -lpng16 -ljpeg -lm <<'C'
#define _POSIX_C_SOURCE 200809L
#include <SDL3/SDL.h>
#include <assert.h>

static SDL_MouseButtonFlags later_pointer(float *x, float *y) {
    if (x) *x = 640;
    if (y) *y = 360;
    return SDL_BUTTON_LMASK;
}
#define SDL_GetMouseState later_pointer
#include "gpu25d.c"

static void push(SDL_Event event) { assert(SDL_PushEvent(&event)); }
static FtInput poll_input(void) {
    FtInput input;
    assert(ft_poll_input(&input));
    return input;
}

int main(void) {
    assert(SDL_Init(SDL_INIT_VIDEO));
    g_eng.width = 1280;
    g_eng.height = 720;
    g_eng.window = SDL_CreateWindow("input check", 1280, 720, SDL_WINDOW_HIDDEN);
    assert(g_eng.window);
    SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    SDL_Event toggle = {.key = {.type = SDL_EVENT_KEY_DOWN, .scancode = SDL_SCANCODE_L}};
    SDL_Event down = {.button = {.type = SDL_EVENT_MOUSE_BUTTON_DOWN, .button = SDL_BUTTON_LEFT, .x = 63, .y = 665}};
    SDL_Event up = {.button = {.type = SDL_EVENT_MOUSE_BUTTON_UP, .button = SDL_BUTTON_LEFT, .x = 640, .y = 360}};
    // Each Q uses the pointer at that key press. Holding it must not clear
    // the tool again, and the next tool selection gets a separate poll.
    SDL_Event pick = {.key = {.type = SDL_EVENT_KEY_DOWN, .scancode = SDL_SCANCODE_Q}};
    push((SDL_Event){.motion = {.type = SDL_EVENT_MOUSE_MOTION, .x = 410, .y = 330}});
    push(pick);
    push((SDL_Event){.key = {.type = SDL_EVENT_KEY_DOWN, .scancode = SDL_SCANCODE_Q, .repeat = true}});
    push((SDL_Event){.motion = {.type = SDL_EVENT_MOUSE_MOTION, .x = 530, .y = 350}});
    push(pick);
    push((SDL_Event){.key = {.type = SDL_EVENT_KEY_DOWN, .scancode = SDL_SCANCODE_4}});
    push((SDL_Event){.motion = {.type = SDL_EVENT_MOUSE_MOTION, .x = 300, .y = 250}});
    push(toggle);
    push(down);
    push((SDL_Event){.motion = {.type = SDL_EVENT_MOUSE_MOTION, .state = SDL_BUTTON_LMASK, .x = 640, .y = 360}});
    push(toggle);
    push(up);
    push(toggle);
    push((SDL_Event){.key = {.type = SDL_EVENT_KEY_DOWN, .scancode = SDL_SCANCODE_1}});
    push(down);
    push(up);
    push(down);
    push((SDL_Event){.type = SDL_EVENT_WINDOW_FOCUS_LOST});

    FtInput first = poll_input();
    assert(first.pick_pressed && first.mouse_x == 410 && first.mouse_y == 330);
    FtInput second = poll_input();
    assert(second.pick_pressed && second.mouse_x == 530 && second.mouse_y == 350);
    FtInput tool = poll_input();
    assert(tool.tool_pressed == 4 && !tool.pick_pressed);
    FtInput a = poll_input();
    assert(a.logistics_pressed && !a.mouse_left_down && a.mouse_x == 300 && a.mouse_y == 250);
    FtInput b = poll_input();
    assert(b.mouse_left_pressed && b.mouse_left_down && b.mouse_x == 63 && b.mouse_y == 665);
    FtInput c = poll_input();
    assert(c.logistics_pressed && c.mouse_left_down && c.mouse_x == 640 && c.mouse_y == 360);
    FtInput d = poll_input();
    assert(d.logistics_pressed && !d.tool_pressed && d.mouse_left_released && !d.mouse_left_down);
    assert(poll_input().tool_pressed == 1);
    assert(poll_input().mouse_left_pressed);
    FtInput e = poll_input();
    assert(e.mouse_left_released && e.mouse_left_pressed && e.mouse_left_down);
    FtInput f = poll_input();
    assert(!f.mouse_left_down && f.mouse_x == 640 && f.mouse_y == 360);
    SDL_DestroyWindow(g_eng.window);
    SDL_Quit();
}
C
ulimit -c 0
SDL_VIDEO_DRIVER=dummy "$tmp/check"
