#include "appearance.h"

/* Keep swatch colors stable when switching between day and night previews. */
static const struct {
    const char *name;
    uint32_t rgb;
} seeds[] = {
    {"Teal", PICO_THEME_DEFAULT_SEED}, {"Blue", 0x81b4ff}, {"Purple", 0xc0a2ff},
    {"Red", 0xff8286}, {"Amber", 0xffc260}, {"Green", 0x83d89b},
};

#define SEED_COUNT (sizeof seeds / sizeof seeds[0])

const char *appearance_color_name(uint32_t seed_rgb)
{
    for (size_t i = 0; i < SEED_COUNT; ++i)
        if (seeds[i].rgb == seed_rgb) return seeds[i].name;
    return "Custom";
}

typedef struct {
    appearance_choice_t draft;
    appearance_change_cb_t change;
    void *context;
} editor_t;

static void release_editor(lv_event_t *e)
{
    lv_free(lv_event_get_user_data(e));
}

static void select_mode(lv_event_t *e)
{
    editor_t *editor = lv_event_get_user_data(e);
    appearance_choice_t next = editor->draft;
    next.dark = lv_obj_get_index(lv_event_get_current_target(e)) == 0;
    editor->change(editor->context, next, false);
}

static void select_color(lv_event_t *e)
{
    editor_t *editor = lv_event_get_user_data(e);
    appearance_choice_t next = editor->draft;
    next.seed_rgb = seeds[lv_obj_get_index(lv_event_get_current_target(e))].rgb;
    editor->change(editor->context, next, false);
}

static void reset_draft(lv_event_t *e)
{
    editor_t *editor = lv_event_get_user_data(e);
    appearance_choice_t defaults = {PICO_THEME_DEFAULT_SEED, true};
    editor->change(editor->context, defaults, false);
}

static void apply_draft(lv_event_t *e)
{
    editor_t *editor = lv_event_get_user_data(e);
    editor->change(editor->context, editor->draft, true);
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

static lv_obj_t *label(lv_obj_t *parent, const char *str, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    lv_label_set_text(obj, str);
    return obj;
}

static lv_obj_t *line(lv_obj_t *list, int height, int gap, uint32_t surface)
{
    lv_obj_t *obj = box(list, lv_pct(100), height, 0, surface);
    lv_obj_set_flex_flow(obj, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(obj, gap, 0);
    return obj;
}

/* Quick settings illustrate the draft only. Leave every part non-interactive. */
static void preview(lv_obj_t *list, const pico_menu_style_t *style, appearance_choice_t draft)
{
    pico_palette_t p = pico_theme_make(draft.seed_rgb, draft.dark);
    bool small = style->compact;
    int inset = small ? 7 : 12;
    lv_obj_t *frame = box(list, lv_pct(100), 148, 20, p.surface);
    lv_obj_set_style_border_width(frame, 1, 0);
    lv_obj_set_style_border_color(frame, lv_color_hex(p.divider), 0);
    lv_obj_set_style_pad_hor(frame, inset, 0);
    lv_obj_align(label(frame, "Preview", style->subtitle, p.muted), LV_ALIGN_TOP_LEFT, 3, 10);

    lv_obj_t *track = line(frame, 40, 4, p.surface);
    lv_obj_align(track, LV_ALIGN_TOP_MID, 0, 34);
    lv_obj_set_flex_align(track, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t *fill = box(track, lv_pct(62), 30, 10, p.primary);
    lv_obj_align(box(fill, 12, 30, 0, p.primary), LV_ALIGN_RIGHT_MID, 0, 0);
    box(track, 4, 40, 2, p.primary);
    lv_obj_t *rest = box(track, 0, 30, 10, p.tonal);
    lv_obj_set_flex_grow(rest, 1);
    box(rest, 12, 30, 0, p.tonal);
    lv_obj_align(pico_icon(rest, PICO_ICON_SUN, p.on_tonal), LV_ALIGN_RIGHT_MID, -6, 0);

    lv_obj_t *tiles = line(frame, 50, 6, p.surface);
    lv_obj_align(tiles, LV_ALIGN_BOTTOM_MID, 0, -12);
    int size = small ? 26 : 36;
    for (int i = 0; i < 2; ++i) {
        lv_obj_t *tile = box(tiles, 0, lv_pct(100), 16, p.panel);
        lv_obj_set_flex_grow(tile, 1);
        lv_obj_t *badge = box(tile, size, size, 11, i ? p.divider : p.primary);
        lv_obj_align(badge, LV_ALIGN_LEFT_MID, small ? 4 : 7, 0);
        lv_obj_center(pico_icon(badge, i ? PICO_ICON_BLUETOOTH : PICO_ICON_WIFI,
                                i ? p.muted : p.on_primary));
        int x = size + (small ? 7 : 15);
        lv_obj_align(label(tile, i ? "Bluetooth" : "Wi-Fi", style->subtitle, p.text),
                     LV_ALIGN_LEFT_MID, x, -8);
        lv_obj_align(label(tile, i ? "Off" : "On", &lv_font_montserrat_12, p.muted),
                     LV_ALIGN_LEFT_MID, x, 9);
    }
}

static void button(lv_obj_t *line, editor_t *editor, const pico_menu_style_t *style,
                   const char *name, bool filled, int radius, lv_event_cb_t click)
{
    const pico_palette_t *p = style->colors;
    lv_obj_t *obj = box(line, 0, lv_pct(100), radius, filled ? p->primary : p->panel);
    lv_obj_set_flex_grow(obj, 1);
    lv_obj_set_style_bg_color(obj, lv_color_hex(filled ? p->on_tonal : p->tonal), LV_STATE_PRESSED);
    lv_obj_center(label(obj, name, style->title, filled ? p->on_primary : p->text));
    pico_menu_on_click(obj, click, editor);
}

static void swatches(lv_obj_t *list, const pico_menu_style_t *style, editor_t *editor)
{
    const pico_palette_t *p = style->colors;
    lv_obj_t *header = box(list, lv_pct(100), 19, 0, p->surface);
    lv_obj_align(label(header, "Accent color", style->subtitle, p->muted), LV_ALIGN_LEFT_MID, 8, 0);
    lv_obj_align(label(header, appearance_color_name(editor->draft.seed_rgb), style->subtitle, p->text),
                 LV_ALIGN_RIGHT_MID, -8, 0);
    lv_obj_t *row = line(list, 48, 0, p->surface);
    int size = style->compact ? 28 : 35;
    for (size_t i = 0; i < SEED_COUNT; ++i) {
        lv_obj_t *hit = box(row, 0, lv_pct(100), 0, p->surface);
        lv_obj_set_flex_grow(hit, 1);
        pico_menu_on_click(hit, select_color, editor);
        lv_obj_t *ring = box(hit, size + 8, size + 8, LV_RADIUS_CIRCLE, p->surface);
        lv_obj_center(ring);
        lv_obj_t *dot = box(ring, size, size, LV_RADIUS_CIRCLE, seeds[i].rgb);
        lv_obj_center(dot);
        if (editor->draft.seed_rgb == seeds[i].rgb) {
            lv_obj_set_style_border_width(ring, 2, 0);
            lv_obj_set_style_border_color(ring, lv_color_hex(p->text), 0);
            lv_obj_center(pico_icon(dot, PICO_ICON_CHECK, 0x172125));
        }
    }
}

void appearance_page(lv_obj_t *list, const pico_menu_style_t *style, appearance_choice_t draft,
                     appearance_change_cb_t change, void *context)
{
    /* Each list owns its callbacks. change() can delete the whole list synchronously. */
    editor_t *editor = lv_malloc(sizeof *editor);
    if (!editor) return;
    *editor = (editor_t){draft, change, context};
    lv_obj_add_event_cb(list, release_editor, LV_EVENT_DELETE, editor);

    lv_obj_set_style_pad_row(list, style->compact ? 10 : 12, 0);
    preview(list, style, draft);
    lv_obj_t *modes = line(list, 44, 6, style->colors->surface);
    button(modes, editor, style, "Dark", draft.dark, 14, select_mode);
    button(modes, editor, style, "Light", !draft.dark, 14, select_mode);
    swatches(list, style, editor);
    lv_obj_t *actions = line(list, 46, 10, style->colors->surface);
    button(actions, editor, style, "Reset", false, LV_RADIUS_CIRCLE, reset_draft);
    button(actions, editor, style, "Apply", true, LV_RADIUS_CIRCLE, apply_draft);
}

void status_page(lv_obj_t *list, const pico_menu_style_t *style)
{
    const pico_palette_t *p = style->colors;
    const struct {
        pico_icon_t icon;
        uint32_t tone;
        const char *title, *detail;
    } states[] = {
        {PICO_ICON_CHECK, p->success, "Up to date", "Latest software installed"},
        {PICO_ICON_INFO, p->info, "Report ready", "Weekly device activity"},
        {PICO_ICON_WIFI, p->warning, "No internet", "Wi-Fi connected"},
        {PICO_ICON_STORAGE, p->error, "Backup failed", "Last backup did not finish"},
    };
    lv_obj_t *heading = label(list, "Status examples", &lv_font_montserrat_14, p->primary);
    lv_obj_set_style_pad_left(heading, 8, 0);
    lv_obj_t *group = pico_menu_group(list);
    for (size_t i = 0; i < sizeof states / sizeof states[0]; ++i) {
        pico_palette_t colors = *p;
        colors.text = states[i].tone;
        pico_menu_style_t entry = *style;
        entry.colors = &colors;
        lv_obj_t *row = pico_menu_row(group, &entry, states[i].icon, states[i].title, states[i].detail);
        lv_obj_set_style_image_recolor(lv_obj_get_child(row, 0), lv_color_hex(states[i].tone), 0);
        lv_obj_set_style_pad_ver(row, style->compact ? 10 : 17, 0);
    }
}
