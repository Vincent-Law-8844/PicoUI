#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "lvgl.h"
#include "showcase.h"
#include "../simulator/pointer.h"

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "line %d: %s failed\n", __LINE__, #expr); exit(1); \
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

static void drag(int from, int to, int y)
{
    mouse(SDL_MOUSEBUTTONDOWN, from, y);
    if (from != to)
        for (int i = 1; i <= 6; ++i)
            mouse(SDL_MOUSEMOTION, from + (to - from) * i / 6, y);
    mouse(SDL_MOUSEBUTTONUP, to, y);
    advance(24);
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

static lv_obj_t *button_named(lv_obj_t *screen, const char *text)
{
    lv_obj_t *label = find_widget(screen, &lv_label_class, text);
    CHECK(label && lv_obj_check_type(lv_obj_get_parent(label), &lv_button_class));
    return lv_obj_get_parent(label);
}

static void tap(lv_obj_t *obj)
{
    lv_area_t a;
    lv_obj_get_coords(obj, &a);
    int x = (a.x1 + a.x2) / 2;
    drag(x, x, (a.y1 + a.y2) / 2);
}

static bool toggle(lv_obj_t *screen, const lv_obj_class_t *type)
{
    lv_obj_t *obj = find_widget(screen, type, NULL);
    CHECK(obj);
    bool before = lv_obj_has_state(obj, LV_STATE_CHECKED);
    tap(obj);
    CHECK(lv_obj_has_state(obj, LV_STATE_CHECKED) != before);
    return !before;
}

int main(int argc, char **argv)
{
    CHECK(argc == 3);
    int width = atoi(argv[1]), height = atoi(argv[2]);
    int nav_y = height - (height <= 240 ? 21 : 28);
    SDL_SetMainReady();
    lv_init();
    lv_display_t *display = lv_sdl_window_create(width, height);
    CHECK(display && sim_pointer_create());
    window_id = SDL_GetWindowID(lv_sdl_window_get_window(display));
    ticks = lv_tick_get();
    lv_tick_set_cb(clock_ms);
    lv_obj_t *screen = lv_screen_active();
    showcase_create(screen, 0);
    advance(24);
    CHECK(showcase_page() == 0);

    /* Both ends wrap. A swipe starting on a button must not also click it. */
    drag(36, 36, nav_y);
    CHECK(showcase_page() == 2);
    drag(width - 36, width - 36, nav_y);
    CHECK(showcase_page() == 0);
    lv_obj_t *add = button_named(screen, LV_SYMBOL_PLUS "  Add");
    tap(add);
    CHECK(lv_obj_has_state(add, LV_STATE_CHECKED));
    lv_area_t bounds;
    lv_obj_get_coords(add, &bounds);
    drag((bounds.x1 + bounds.x2) / 2, 30, (bounds.y1 + bounds.y2) / 2);
    CHECK(lv_obj_has_state(add, LV_STATE_CHECKED));
    CHECK(showcase_page() == 1);
    drag(36, 36, nav_y);
    CHECK(showcase_page() == 0);
    drag(width - 36, width - 36, nav_y);
    CHECK(showcase_page() == 1);
    bool state = toggle(screen, &lv_switch_class);
    toggle(screen, &lv_checkbox_class);
    drag(3 * width / 4, width / 4, 20);
    CHECK(showcase_page() == 2);

    lv_obj_t *slider = find_widget(screen, &lv_slider_class, NULL);
    CHECK(slider);
    lv_area_t a;
    lv_obj_get_coords(slider, &a);
    drag(a.x1 + 4, a.x2 - 4, (a.y1 + a.y2) / 2);
    CHECK(showcase_page() == 2);
    int32_t high = lv_slider_get_value(slider);
    drag(a.x2 - 4, a.x1 + 4, (a.y1 + a.y2) / 2);
    CHECK(showcase_page() == 2);
    CHECK(high - lv_slider_get_value(slider) >
          (lv_slider_get_max_value(slider) - lv_slider_get_min_value(slider)) / 2);

    lv_obj_t *meter = find_widget(screen, &lv_bar_class, NULL);
    CHECK(meter && lv_bar_get_value(meter) == lv_slider_get_value(slider));
    int start = lv_slider_get_value(slider);
    tap(button_named(screen, LV_SYMBOL_PLUS));
    CHECK(lv_slider_get_value(slider) == start + 5);
    CHECK(lv_bar_get_value(meter) == start + 5);
    tap(button_named(screen, LV_SYMBOL_REFRESH "  65%"));
    CHECK(lv_slider_get_value(slider) == 65 && lv_bar_get_value(meter) == 65);

    drag(width / 4, 3 * width / 4, 20);
    CHECK(showcase_page() == 1);
    lv_obj_t *sw = find_widget(screen, &lv_switch_class, NULL);
    CHECK(sw && lv_obj_has_state(sw, LV_STATE_CHECKED) == state);
    drag(36, 36, nav_y);
    CHECK(showcase_page() == 0);
    lv_deinit();
    return 0;
}
