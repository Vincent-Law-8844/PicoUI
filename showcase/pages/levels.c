#include "page.h"

/* Slider, meter, stepper and reset all edit the same in-memory value. */
static struct {
    lv_obj_t *slider, *meter, *value, *minus, *plus, *reset;
} levels;

static void update(lv_event_t *event)
{
    lv_obj_t *source = event ? lv_event_get_target_obj(event) : NULL;
    int value = lv_slider_get_value(levels.slider);
    if (source == levels.minus) value -= 5;
    if (source == levels.plus) value += 5;
    if (source == levels.reset) value = 65;
    if (source != levels.slider) lv_slider_set_value(levels.slider, value, LV_ANIM_OFF);
    value = lv_slider_get_value(levels.slider);
    lv_bar_set_value(levels.meter, value, LV_ANIM_OFF);
    lv_label_set_text_fmt(levels.value, "%d%%", value);
    lv_obj_set_state(levels.minus, LV_STATE_DISABLED, value == 0);
    lv_obj_set_state(levels.plus, LV_STATE_DISABLED, value == 100);
}

void levels_page(const page_layout_t *p)
{
    int length = p->width - 2 * p->inset - (p->width < 260 ? 90 : 108);
    row_name(p, 0, "Slider");
    levels.slider = pico_slider(p->card, 65);
    lv_obj_set_width(levels.slider, length);
    place_control(p, levels.slider, 0, 4);
    lv_obj_add_event_cb(levels.slider, update, LV_EVENT_VALUE_CHANGED, NULL);

    row_name(p, 1, "Progress");
    levels.meter = pico_progress(p->card, 65);
    lv_obj_set_width(levels.meter, length);
    place_control(p, levels.meter, 1, 4);

    row_name(p, 2, "Stepper");
    int h = LV_MIN(p->button_h, p->width < 260 ? 34 : 42);
    int gap = p->width < 260 ? 52 : 68;
    levels.minus = row_button(p, 2, h + gap, h, PICO_TONAL, LV_SYMBOL_MINUS);
    levels.plus = row_button(p, 2, 0, h, PICO_TONAL, LV_SYMBOL_PLUS);
    levels.value = lv_label_create(p->card);
    lv_obj_set_width(levels.value, gap);
    lv_obj_set_style_text_align(levels.value, LV_TEXT_ALIGN_CENTER, 0);
    place_control(p, levels.value, 2, h);

    row_name(p, 3, "Reset");
    levels.reset = row_button(p, 3, 0, p->button_w, PICO_FILLED, LV_SYMBOL_REFRESH "  65%");
    lv_obj_add_event_cb(levels.minus, update, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(levels.plus, update, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(levels.reset, update, LV_EVENT_CLICKED, NULL);
    update(NULL);
}
