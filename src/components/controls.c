#include "picoui/picoui.h"

static void fill(lv_obj_t *obj, uint32_t color, lv_style_selector_t selector)
{
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), selector);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, selector);
}

static void reset(lv_obj_t *obj, int radius)
{
    lv_obj_remove_style_all(obj);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_style_radius(obj, radius, 0);
}

lv_obj_t *pico_card(lv_obj_t *parent)
{
    return pico_card_with_palette(parent, &pico_light);
}

lv_obj_t *pico_card_with_palette(lv_obj_t *parent, const pico_palette_t *palette)
{
    lv_obj_t *card = lv_obj_create(parent);
    reset(card, 24);
    fill(card, palette->panel, 0);
    lv_obj_set_style_text_color(card, lv_color_hex(palette->text), 0);
    return card;
}

lv_obj_t *pico_button(lv_obj_t *parent, pico_button_kind_t kind, const char *text)
{
    return pico_button_with_palette(parent, kind, text, &pico_light);
}

lv_obj_t *pico_button_with_palette(lv_obj_t *parent, pico_button_kind_t kind, const char *text,
                                   const pico_palette_t *palette)
{
    lv_obj_t *btn = lv_button_create(parent);
    reset(btn, LV_RADIUS_CIRCLE);
    lv_obj_set_size(btn, 112, 44);
    if (kind == PICO_FILLED) {
        fill(btn, palette->primary, 0);
        lv_obj_set_style_text_color(btn, lv_color_hex(palette->on_primary), 0);
    } else {
        lv_obj_set_style_text_color(btn, lv_color_hex(palette->on_tonal), 0);
        if (kind == PICO_TONAL) {
            fill(btn, palette->tonal, 0);
        } else {
            lv_obj_set_style_border_width(btn, 1, 0);
            lv_obj_set_style_border_color(btn, lv_color_hex(palette->outline), 0);
        }
    }
    fill(btn, palette->primary, LV_STATE_CHECKED);
    lv_obj_set_style_border_width(btn, 0, LV_STATE_CHECKED);
    lv_obj_set_style_text_color(btn, lv_color_hex(palette->on_primary), LV_STATE_CHECKED);
    fill(btn, palette->on_tonal, LV_STATE_PRESSED);
    lv_obj_set_style_text_color(btn, lv_color_hex(palette->on_primary), LV_STATE_PRESSED);
    lv_obj_set_style_opa(btn, LV_OPA_40, LV_STATE_DISABLED);
    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    return btn;
}

void pico_button_set_text(lv_obj_t *button, const char *text)
{
    lv_label_set_text(lv_obj_get_child(button, 0), text);
}

lv_obj_t *pico_switch(lv_obj_t *parent, bool checked)
{
    return pico_switch_with_palette(parent, checked, &pico_light);
}

lv_obj_t *pico_switch_with_palette(lv_obj_t *parent, bool checked, const pico_palette_t *palette)
{
    lv_obj_t *sw = lv_switch_create(parent);
    reset(sw, LV_RADIUS_CIRCLE);
    lv_obj_set_size(sw, 52, 32);
    fill(sw, palette->divider, 0);
    lv_obj_set_style_border_color(sw, lv_color_hex(palette->outline), 0);
    lv_obj_set_style_border_width(sw, 2, 0);
    lv_obj_set_style_border_width(sw, 0, LV_STATE_CHECKED);
    fill(sw, palette->primary, LV_STATE_CHECKED);
    fill(sw, palette->muted, LV_PART_KNOB);
    fill(sw, palette->on_primary, LV_PART_KNOB | LV_STATE_CHECKED);
    lv_obj_set_style_radius(sw, LV_RADIUS_CIRCLE, LV_PART_KNOB);
    lv_obj_set_style_pad_all(sw, -7, LV_PART_KNOB);
    lv_obj_set_style_pad_all(sw, -4, LV_PART_KNOB | LV_STATE_CHECKED);
    lv_obj_set_state(sw, LV_STATE_CHECKED, checked);
    lv_obj_set_style_anim_duration(sw, 140, 0);
    return sw;
}

lv_obj_t *pico_checkbox(lv_obj_t *parent, bool checked)
{
    return pico_checkbox_with_palette(parent, checked, &pico_light);
}

lv_obj_t *pico_checkbox_with_palette(lv_obj_t *parent, bool checked, const pico_palette_t *palette)
{
    lv_obj_t *box = lv_checkbox_create(parent);
    reset(box, 0);
    lv_checkbox_set_text_static(box, "");
    lv_obj_set_size(box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_pad_all(box, 3, LV_PART_INDICATOR);
    lv_obj_set_style_radius(box, 5, LV_PART_INDICATOR);
    lv_obj_set_style_border_width(box, 2, LV_PART_INDICATOR);
    lv_obj_set_style_border_color(box, lv_color_hex(palette->outline), LV_PART_INDICATOR);
    lv_style_selector_t on = LV_PART_INDICATOR | LV_STATE_CHECKED;
    fill(box, palette->primary, on);
    lv_obj_set_style_border_width(box, 0, on);
    lv_obj_set_style_text_color(box, lv_color_hex(palette->on_primary), on);
    lv_obj_set_style_bg_image_src(box, LV_SYMBOL_OK, on);
    lv_obj_set_state(box, LV_STATE_CHECKED, checked);
    return box;
}

static void track(lv_obj_t *obj, const pico_palette_t *palette)
{
    reset(obj, LV_RADIUS_CIRCLE);
    lv_obj_set_size(obj, 120, 10);
    fill(obj, palette->tonal, 0);
    fill(obj, palette->primary, LV_PART_INDICATOR);
    lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
}

lv_obj_t *pico_slider(lv_obj_t *parent, int value)
{
    return pico_slider_with_palette(parent, value, &pico_light);
}

lv_obj_t *pico_slider_with_palette(lv_obj_t *parent, int value, const pico_palette_t *palette)
{
    lv_obj_t *slider = lv_slider_create(parent);
    track(slider, palette);
    fill(slider, palette->primary, LV_PART_KNOB);
    lv_obj_set_style_radius(slider, 4, LV_PART_KNOB);
    lv_obj_set_style_pad_ver(slider, 10, LV_PART_KNOB);
    lv_obj_set_style_pad_hor(slider, -1, LV_PART_KNOB);
    lv_obj_set_ext_click_area(slider, 12);
    lv_obj_set_press_lock(slider, true);
    lv_obj_set_gesture_bubble(slider, false);
    lv_slider_set_range(slider, 0, 100);
    lv_slider_set_value(slider, value, LV_ANIM_OFF);
    return slider;
}

lv_obj_t *pico_progress(lv_obj_t *parent, int value)
{
    return pico_progress_with_palette(parent, value, &pico_light);
}

lv_obj_t *pico_progress_with_palette(lv_obj_t *parent, int value, const pico_palette_t *palette)
{
    lv_obj_t *bar = lv_bar_create(parent);
    track(bar, palette);
    lv_bar_set_range(bar, 0, 100);
    lv_bar_set_value(bar, value, LV_ANIM_OFF);
    return bar;
}
