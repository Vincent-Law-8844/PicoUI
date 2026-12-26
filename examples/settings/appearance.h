#pragma once

#include "picoui/menu.h"

typedef struct {
    uint32_t seed_rgb;
    bool dark;
} appearance_choice_t;

typedef void (*appearance_change_cb_t)(void *context, appearance_choice_t choice, bool apply);

void appearance_page(lv_obj_t *list, const pico_menu_style_t *style, appearance_choice_t draft,
                     appearance_change_cb_t change, void *context);
void status_page(lv_obj_t *list, const pico_menu_style_t *style);
const char *appearance_color_name(uint32_t seed_rgb);
