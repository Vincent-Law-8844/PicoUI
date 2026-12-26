#pragma once

#include <SDL.h>
#include "lvgl.h"

/* Single-window simulator. SDL watches may run off the UI thread. */
static SDL_atomic_t sim_wheel_pending;
enum { SIM_WHEEL_SCALE = 1024, SIM_WHEEL_PIXELS = 36 };

static int SDLCALL sim_wheel_watch(void *data, SDL_Event *event)
{
    if (event->type != SDL_MOUSEWHEEL || event->wheel.windowID != (Uint32)(uintptr_t)data)
        return 1;

    float y = event->wheel.y;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    if (event->wheel.preciseY != 0) y = event->wheel.preciseY;
#endif
    if (event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) y = -y;
    SDL_AtomicAdd(&sim_wheel_pending, (int)(y * SIM_WHEEL_PIXELS * SIM_WHEEL_SCALE));
    return 1;
}

static void sim_wheel_scroll(lv_timer_t *timer)
{
    int delta = SDL_AtomicSet(&sim_wheel_pending, 0);
    if (!delta) return;
    lv_indev_t *mouse = lv_timer_get_user_data(timer);
    lv_display_t *display = lv_indev_get_display(mouse);
    if (!display || lv_indev_get_state(mouse) == LV_INDEV_STATE_PRESSED) return;

    /* Each page fills the window. Hit-test afresh even before the first click. */
    lv_obj_t *screen = lv_display_get_screen_active(display);
    lv_obj_update_layout(screen);
    lv_point_t center = {lv_display_get_horizontal_resolution(display) / 2,
                         lv_display_get_vertical_resolution(display) / 2};
    lv_obj_t *obj = lv_indev_search_obj(screen, &center);
    while (obj && (!lv_obj_is_scrollable(obj) || !(lv_obj_get_scroll_dir(obj) & LV_DIR_VER)))
        obj = lv_obj_get_parent(obj);
    if (!obj) return;

    int dy = delta / SIM_WHEEL_SCALE;
    if (dy) lv_obj_scroll_by_bounded(obj, 0, dy, LV_ANIM_OFF);
    SDL_AtomicAdd(&sim_wheel_pending, delta % SIM_WHEEL_SCALE);
}

static void sim_wheel_delete(lv_event_t *event)
{
    lv_timer_t *timer = lv_event_get_user_data(event);
    lv_indev_t *mouse = lv_timer_get_user_data(timer);
    SDL_DelEventWatch(sim_wheel_watch, lv_indev_get_user_data(mouse));
    lv_timer_delete(timer);
    SDL_AtomicSet(&sim_wheel_pending, 0);
}

static inline lv_indev_t *sim_pointer_create(void)
{
    lv_indev_t *mouse = lv_sdl_mouse_create();
    if (mouse) {
        /* SDL may deliver a slow swipe as one-pixel steps with idle frames in between. */
        lv_indev_set_gesture_min_velocity(mouse, 0);
        lv_indev_set_gesture_min_distance(mouse, 32);
        SDL_Window *window = lv_sdl_window_get_window(lv_indev_get_display(mouse));
        void *id = (void *)(uintptr_t)SDL_GetWindowID(window);
        lv_timer_t *timer = lv_timer_create(sim_wheel_scroll, LV_DEF_REFR_PERIOD, mouse);
        lv_indev_set_user_data(mouse, id);
        lv_indev_add_event_cb(mouse, sim_wheel_delete, LV_EVENT_DELETE, timer);
        SDL_AddEventWatch(sim_wheel_watch, id);
    }
    return mouse;
}
