#include "picoui/menu.h"

static lv_obj_t *column(lv_obj_t *parent, int32_t gap)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_size(obj, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(obj, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(obj, gap, 0);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_clickable(obj, false);
    return obj;
}

static lv_obj_t *line(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t rgb)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_width(label, lv_pct(100));
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(rgb), 0);
    return label;
}

lv_obj_t *pico_menu_list(lv_obj_t *parent, const pico_menu_style_t *style, const char *title)
{
    const pico_palette_t *colors = style->colors;
    bool small = style->compact;
    lv_obj_t *list = column(parent, small ? 10 : 14);
    lv_obj_set_height(list, lv_pct(100));
    lv_obj_set_scrollable(list, true);
    lv_obj_set_clickable(list, true);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(list, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_width(list, 3, LV_PART_SCROLLBAR);
    lv_obj_set_style_pad_right(list, small ? 2 : 4, LV_PART_SCROLLBAR);
    lv_obj_set_style_pad_ver(list, 5, LV_PART_SCROLLBAR);
    lv_obj_set_style_radius(list, LV_RADIUS_CIRCLE, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_color(list, lv_color_hex(colors->muted), LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(list, LV_OPA_60, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_color(list, lv_color_hex(colors->surface), 0);
    lv_obj_set_style_bg_opa(list, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(list, small ? 8 : 12, 0);
    lv_obj_set_style_pad_top(list, small ? 12 : 20, 0);
    lv_obj_t *heading = line(list, title, style->heading, colors->text);
    lv_obj_set_style_pad_left(heading, small ? 6 : 8, 0);
    return list;
}

lv_obj_t *pico_menu_group(lv_obj_t *list)
{
    lv_obj_t *group = column(list, 2);
    lv_obj_set_style_radius(group, 20, 0);
    lv_obj_set_style_clip_corner(group, true, 0);
    return group;
}

lv_obj_t *pico_menu_row(lv_obj_t *group, const pico_menu_style_t *style,
                        pico_icon_t icon, const char *title, const char *subtitle)
{
    const pico_palette_t *colors = style->colors;
    bool small = style->compact;
    lv_obj_t *row = lv_obj_create(group);
    lv_obj_remove_style_all(row);
    lv_obj_set_scrollable(row, false);
    lv_obj_set_clickable(row, false);
    lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_min_height(row, small ? 52 : 60, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(row, small ? 12 : 16, 0);
    /* Center the content even when the minimum touch height adds space. */
    int32_t content = lv_font_get_line_height(style->title);
    if (subtitle) content += 2 + lv_font_get_line_height(style->subtitle);
    content = LV_MAX(content, 24);
    lv_obj_set_style_pad_ver(row, LV_MAX(8, ((small ? 52 : 60) - content) / 2), 0);
    lv_obj_set_style_pad_column(row, small ? 10 : 14, 0);
    lv_obj_set_style_radius(row, 4, 0);
    lv_obj_set_style_bg_color(row, lv_color_hex(colors->panel), 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(row, lv_color_hex(colors->tonal), LV_STATE_PRESSED);
    pico_icon(row, icon, colors->muted);
    lv_obj_t *copy = column(row, 2);
    lv_obj_set_flex_grow(copy, 1);
    line(copy, title, style->title, colors->text);
    if (subtitle) line(copy, subtitle, style->subtitle, colors->muted);
    return row;
}

void pico_menu_on_click(lv_obj_t *row, lv_event_cb_t callback, void *data)
{
    lv_obj_set_clickable(row, true);
    lv_obj_add_event_cb(row, callback, LV_EVENT_CLICKED, data);
}

lv_obj_t *pico_menu_back(lv_obj_t *parent, const pico_menu_style_t *style,
                         lv_event_cb_t callback, void *data)
{
    const pico_palette_t *colors = style->colors;
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_remove_style_all(button);
    lv_obj_set_scrollable(button, false);
    lv_obj_set_size(button, 38, 38);
    lv_obj_set_ext_click_area(button, 5);
    lv_obj_set_style_radius(button, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(colors->panel), 0);
    lv_obj_set_style_bg_color(button, lv_color_hex(colors->tonal), LV_STATE_PRESSED);
    lv_obj_center(pico_icon(button, PICO_ICON_BACK, colors->text));
    pico_menu_on_click(button, callback, data);
    return button;
}
