#include "page.h"

static void filter_changed(lv_event_t *event)
{
    lv_obj_t *chip = lv_event_get_target_obj(event);
    bool selected = lv_obj_has_state(chip, LV_STATE_CHECKED);
    pico_button_set_text(chip, selected ? LV_SYMBOL_OK "  Travel" : "Travel");
}

static void choose(lv_event_t *event)
{
    lv_obj_add_state(lv_event_get_target_obj(event), LV_STATE_CHECKED);
    lv_obj_remove_state(lv_event_get_user_data(event), LV_STATE_CHECKED);
}

void selection_page(const page_layout_t *p)
{
    row_name(p, 0, "Switch");
    lv_obj_t *sw = pico_switch(p->card, true);
    if (p->button_h < 32) lv_obj_set_size(sw, 44, 26);
    lv_obj_set_ext_click_area(sw, 4);
    place_control(p, sw, 0, 0);

    row_name(p, 1, "Checkbox");
    lv_obj_t *box = pico_checkbox(p->card, true);
    lv_obj_set_ext_click_area(box, 6);
    place_control(p, box, 1, 0);

    row_name(p, 2, "Filter chip");
    lv_obj_t *chip = row_button(p, 2, 0, p->button_w, PICO_OUTLINED, "Travel");
    lv_obj_set_style_radius(chip, 10, 0);
    lv_obj_set_checkable(chip, true);
    lv_obj_add_event_cb(chip, filter_changed, LV_EVENT_VALUE_CHANGED, NULL);

    row_name(p, 3, "Choice");
    int w = (p->button_w - p->gap) / 2;
    lv_obj_t *a = row_button(p, 3, w + p->gap, w, PICO_TONAL, "A");
    lv_obj_t *b = row_button(p, 3, 0, w, PICO_TONAL, "B");
    lv_obj_add_state(a, LV_STATE_CHECKED);
    lv_obj_add_event_cb(a, choose, LV_EVENT_CLICKED, b);
    lv_obj_add_event_cb(b, choose, LV_EVENT_CLICKED, a);
}
