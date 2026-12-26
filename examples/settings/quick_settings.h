#pragma once

#include "picoui/menu.h"

typedef enum {
    QUICK_WIFI, QUICK_BLUETOOTH, QUICK_SAVER, QUICK_MOTION, QUICK_FOCUS,
    QUICK_ROTATE, QUICK_TORCH, QUICK_CAST, QUICK_SYNC, QUICK_COUNT
} quick_id_t;

typedef void (*quick_toggle_cb_t)(void *context, quick_id_t id);

void quick_settings_page(lv_obj_t *list, const pico_menu_style_t *style,
                         const bool states[QUICK_COUNT], quick_toggle_cb_t toggle, void *context);
