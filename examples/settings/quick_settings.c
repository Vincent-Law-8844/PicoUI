#include "quick_settings.h"

typedef enum { ONE_BY_ONE, ONE_BY_TWO, ONE_BY_FOUR, TWO_BY_TWO } tile_size_t;

typedef struct {
    quick_id_t id;
    tile_size_t size;
    int row, column;
    pico_icon_t icon;
    const char *name;
} tile_t;

/* Coordinates and sizes are in grid cells (rows first). */
static const tile_t tiles[] = {
    {QUICK_WIFI,      ONE_BY_TWO,  0, 0, PICO_ICON_WIFI,      "Wi-Fi"},
    {QUICK_BLUETOOTH, ONE_BY_TWO,  0, 2, PICO_ICON_BLUETOOTH, "Bluetooth"},
    {QUICK_SAVER,     TWO_BY_TWO,  1, 0, PICO_ICON_BATTERY,   "Battery saver"},
    {QUICK_FOCUS,     ONE_BY_ONE,  1, 2, PICO_ICON_FOCUS,     NULL},
    {QUICK_ROTATE,    ONE_BY_ONE,  1, 3, PICO_ICON_ROTATE,    NULL},
    {QUICK_TORCH,     ONE_BY_ONE,  2, 2, PICO_ICON_TORCH,     NULL},
    {QUICK_CAST,      ONE_BY_ONE,  2, 3, PICO_ICON_CAST,      NULL},
    {QUICK_MOTION,    ONE_BY_FOUR, 3, 0, PICO_ICON_SENSOR,    "Motion sensor"},
    {QUICK_SYNC,      ONE_BY_FOUR, 4, 0, PICO_ICON_SYNC,      "Sync settings"},
};

typedef struct {
    quick_toggle_cb_t toggle;
    void *context;
} quick_page_t;

static void release_page(lv_event_t *event)
{
    lv_free(lv_event_get_user_data(event));
}

static void clicked(lv_event_t *event)
{
    quick_page_t *page = lv_event_get_user_data(event);
    lv_obj_t *obj = lv_event_get_current_target(event);
    quick_id_t id = (quick_id_t)(uintptr_t)lv_obj_get_user_data(obj);
    page->toggle(page->context, id);
}

static lv_obj_t *box(lv_obj_t *parent, int width, int height, int radius, uint32_t color)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_size(obj, width, height);
    lv_obj_set_style_radius(obj, radius, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    return obj;
}

static lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_label_set_text(obj, text);
    return obj;
}

static void draw_tile(lv_obj_t *grid, const pico_menu_style_t *style, const tile_t *spec,
                      int cell, int gap, bool on, quick_page_t *page)
{
    const pico_palette_t *p = style->colors;
    bool small = style->compact;
    bool single = spec->size == ONE_BY_ONE;
    bool large = spec->size == TWO_BY_TWO;
    bool wide = spec->size == ONE_BY_FOUR;
    int step = cell + gap;
    int width = (single ? 1 : wide ? 4 : 2) * step - gap;
    int height = large ? width : cell;
    int radius = single ? LV_RADIUS_CIRCLE : large ? 24 : 20;
    uint32_t bg = !on ? p->panel : single ? p->primary : p->tonal;
    lv_obj_t *tile = box(grid, width, height, radius, bg);
    lv_obj_set_pos(tile, spec->column * step, spec->row * step);
    lv_obj_set_checked(tile, on);
    uint32_t pressed = single && on ? p->on_tonal : on ? p->panel : p->divider;
    lv_obj_set_style_bg_color(tile, lv_color_hex(pressed), LV_STATE_PRESSED);
    lv_obj_set_style_outline_color(tile, lv_color_hex(p->primary), LV_STATE_PRESSED);
    lv_obj_set_style_outline_width(tile, 2, LV_STATE_PRESSED);
    lv_obj_set_style_outline_pad(tile, -2, LV_STATE_PRESSED);
    lv_obj_set_user_data(tile, (void *)(uintptr_t)spec->id);
    pico_menu_on_click(tile, clicked, page);

    if (single) {
        lv_obj_t *icon = pico_icon(tile, spec->icon, on ? p->on_primary : p->text);
        lv_obj_center(icon);
        return;
    }

    int size = small ? 32 : 44;
    int inset = small ? 5 : 9;
    lv_obj_t *badge = box(tile, size, size, 13, on ? p->primary : p->divider);
    lv_obj_align(badge, large ? LV_ALIGN_TOP_LEFT : LV_ALIGN_LEFT_MID, inset, large ? inset : 0);
    lv_obj_center(pico_icon(badge, spec->icon, on ? p->on_primary : p->muted));

    const lv_font_t *font = wide || large ? (small ? &lv_font_montserrat_14 : style->title)
                                         : style->subtitle;
    lv_obj_t *title = label(tile, spec->name, font, on ? p->on_tonal : p->text);
    lv_obj_t *state = label(tile, on ? "On" : "Off", style->subtitle, on ? p->primary : p->muted);
    int x = size + inset + (small ? 4 : 7);
    if (large) {
        lv_obj_align(title, LV_ALIGN_BOTTOM_LEFT, small ? 7 : 13, small ? -30 : -38);
        lv_obj_align(state, LV_ALIGN_BOTTOM_LEFT, small ? 7 : 13, small ? -10 : -15);
    } else if (wide) {
        lv_obj_align(title, LV_ALIGN_LEFT_MID, x, 0);
        lv_obj_align(state, LV_ALIGN_RIGHT_MID, small ? -14 : -20, 0);
    } else {
        lv_obj_align(title, LV_ALIGN_LEFT_MID, x, -9);
        lv_obj_align(state, LV_ALIGN_LEFT_MID, x, 9);
    }
}

void quick_settings_page(lv_obj_t *list, const pico_menu_style_t *style,
                         const bool states[QUICK_COUNT], quick_toggle_cb_t toggle, void *context)
{
    quick_page_t *page = lv_malloc(sizeof *page);
    if (!page) return;
    *page = (quick_page_t){toggle, context};
    lv_obj_add_event_cb(list, release_page, LV_EVENT_DELETE, page);

    lv_obj_set_style_pad_row(list, 8, 0);
    lv_obj_set_style_pad_bottom(list, 6, 0);
    lv_obj_update_layout(list);
    int gap = style->compact ? 8 : 12;
    int available = lv_obj_get_content_width(list);
    int cell = LV_MIN(65, (available - 3 * gap) / 4);
    int width = 4 * cell + 3 * gap;
    lv_obj_t *grid = box(list, width, 5 * cell + 4 * gap, 0, style->colors->surface);
    lv_obj_set_style_margin_left(grid, (available - width) / 2, 0);
    for (size_t i = 0; i < sizeof tiles / sizeof tiles[0]; ++i)
        draw_tile(grid, style, &tiles[i], cell, gap, states[tiles[i].id], page);
}
