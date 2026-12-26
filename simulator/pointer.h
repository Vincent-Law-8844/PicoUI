#pragma once

#include "lvgl.h"

static inline lv_indev_t *sim_pointer_create(void)
{
    lv_indev_t *mouse = lv_sdl_mouse_create();
    if (mouse) {
        /* SDL may deliver a slow swipe as one-pixel steps with idle frames in between. */
        lv_indev_set_gesture_min_velocity(mouse, 0);
        lv_indev_set_gesture_min_distance(mouse, 32);
    }
    return mouse;
}
