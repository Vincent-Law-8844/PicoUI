#pragma once

#include "picoui/picoui.h"
#include "picoui/icons.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Fonts and colors are supplied by the host. The template needs no SDL or
 * particular built-in Montserrat sizes. */
typedef struct {
    const pico_palette_t *colors;
    const lv_font_t *heading, *title, *subtitle;
    bool compact;
} pico_menu_style_t;

/* The list fills its parent and scrolls vertically. Add groups or custom
 * content as children. Each group rounds its first and last row together. */
lv_obj_t *pico_menu_list(lv_obj_t *parent, const pico_menu_style_t *style, const char *title);
lv_obj_t *pico_menu_group(lv_obj_t *list);

/* Add a trailing control or value as a child of the returned row. The row
 * copies both strings. Pass NULL for a single line. */
lv_obj_t *pico_menu_row(lv_obj_t *group, const pico_menu_style_t *style,
                        pico_icon_t icon, const char *title, const char *subtitle);
void pico_menu_on_click(lv_obj_t *row, lv_event_cb_t callback, void *data);
lv_obj_t *pico_menu_back(lv_obj_t *parent, const pico_menu_style_t *style,
                         lv_event_cb_t callback, void *data);

#ifdef __cplusplus
}
#endif
