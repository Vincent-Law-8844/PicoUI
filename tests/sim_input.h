#pragma once

#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "lvgl.h"
#include "../simulator/pointer.h"

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "%s:%d: %s failed\n", __FILE__, __LINE__, #expr); exit(1); \
} } while (0)

static Uint32 window_id;
static uint32_t ticks;
static uint32_t clock_ms(void) { return ticks; }

/* Drive the same mouse events as the simulator, without waiting in real time. */
static void advance(int frames)
{
    while (frames--) {
        ticks += 16;
        lv_timer_handler();
    }
}

static void mouse(Uint32 type, int x, int y)
{
    SDL_Event event = {0};
    event.type = type;
    if (type == SDL_MOUSEMOTION) {
        event.motion.windowID = window_id;
        event.motion.state = SDL_BUTTON_LMASK;
        event.motion.x = x;
        event.motion.y = y;
    } else {
        event.button.windowID = window_id;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED : SDL_RELEASED;
        event.button.x = x;
        event.button.y = y;
    }
    CHECK(SDL_PushEvent(&event) == 1);
    advance(1);
}

static void drag_to(int x1, int y1, int x2, int y2)
{
    mouse(SDL_MOUSEBUTTONDOWN, x1, y1);
    if (x1 != x2 || y1 != y2)
        for (int i = 1; i <= 6; ++i)
            mouse(SDL_MOUSEMOTION, x1 + (x2 - x1) * i / 6, y1 + (y2 - y1) * i / 6);
    mouse(SDL_MOUSEBUTTONUP, x2, y2);
    advance(24);
}

static void drag(int from, int to, int y)
{
    drag_to(from, y, to, y);
}

static lv_obj_t *find_widget(lv_obj_t *obj, const lv_obj_class_t *type, const char *text)
{
    if (!lv_obj_is_visible(obj)) return NULL;
    if (lv_obj_check_type(obj, type) && !lv_obj_has_state(obj, LV_STATE_DISABLED)) {
        if (!text || !strcmp(lv_label_get_text(obj), text)) return obj;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(obj); ++i) {
        lv_obj_t *result = find_widget(lv_obj_get_child(obj, i), type, text);
        if (result) return result;
    }
    return NULL;
}

static void tap(lv_obj_t *obj)
{
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    int x = (a.x1 + a.x2) / 2;
    drag(x, x, (a.y1 + a.y2) / 2);
}

static lv_obj_t *sim_init(int width, int height)
{
    SDL_SetMainReady();
    lv_init();
    lv_display_t *display = lv_sdl_window_create(width, height);
    CHECK(display && sim_pointer_create());
    window_id = SDL_GetWindowID(lv_sdl_window_get_window(display));
    ticks = lv_tick_get();
    lv_tick_set_cb(clock_ms);
    return lv_screen_active();
}
