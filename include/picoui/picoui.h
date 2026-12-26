#pragma once

#include "lvgl.h"

#if !LV_VERSION_CHECK(9, 6, 0) || LVGL_VERSION_MINOR != 6 || LVGL_VERSION_PATCH != 0
#error "PicoUI currently targets LVGL 9.6.0"
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t surface, panel, text, muted, divider;
    uint32_t primary, on_primary, tonal, on_tonal, outline, accent;
} pico_palette_t;

extern const pico_palette_t pico_light;

typedef enum {
    PICO_FILLED,
    PICO_TONAL,
    PICO_OUTLINED
} pico_button_kind_t;

/* The caller owns layout and events. Returned widgets belong to their LVGL parent. */
lv_obj_t *pico_card(lv_obj_t *parent);
lv_obj_t *pico_button(lv_obj_t *parent, pico_button_kind_t kind, const char *text);
void pico_button_set_text(lv_obj_t *button, const char *text);
lv_obj_t *pico_switch(lv_obj_t *parent, bool checked);
lv_obj_t *pico_checkbox(lv_obj_t *parent, bool checked);
lv_obj_t *pico_slider(lv_obj_t *parent, int value);
lv_obj_t *pico_progress(lv_obj_t *parent, int value);

#ifdef __cplusplus
}
#endif
