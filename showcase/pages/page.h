#pragma once

#include "picoui/picoui.h"

typedef struct {
    lv_obj_t *card;
    int width, height, inset, button_w, button_h, gap;
} page_layout_t;

int row_center(const page_layout_t *layout, int row);
void row_name(const page_layout_t *layout, int row, const char *name);
void place_control(const page_layout_t *layout, lv_obj_t *obj, int row, int offset);
lv_obj_t *row_button(const page_layout_t *layout, int row, int offset, int width,
                     pico_button_kind_t kind, const char *text);

void buttons_page(const page_layout_t *layout);
void selection_page(const page_layout_t *layout);
void levels_page(const page_layout_t *layout);
