#include "page.h"

typedef struct {
    const char *off, *on;
} captions_t;

static void toggle_text(lv_event_t *event)
{
    lv_obj_t *button = lv_event_get_target_obj(event);
    const captions_t *text = lv_event_get_user_data(event);
    pico_button_set_text(button, lv_obj_has_state(button, LV_STATE_CHECKED) ? text->on : text->off);
}

static void toggle_button(const page_layout_t *p, int row, int offset, int width,
                          pico_button_kind_t kind, captions_t *text)
{
    lv_obj_t *button = row_button(p, row, offset, width, kind, text->off);
    lv_obj_set_checkable(button, true);
    lv_obj_add_event_cb(button, toggle_text, LV_EVENT_VALUE_CHANGED, text);
}

void buttons_page(const page_layout_t *p)
{
    static captions_t add   = {LV_SYMBOL_PLUS "  Add", LV_SYMBOL_OK "  Added"};
    static captions_t play  = {LV_SYMBOL_PLAY "  Play", LV_SYMBOL_PAUSE "  Pause"};
    static captions_t save  = {"Save", LV_SYMBOL_OK "  Saved"};
    static captions_t sound = {LV_SYMBOL_VOLUME_MAX, LV_SYMBOL_MUTE};
    static captions_t view  = {LV_SYMBOL_EYE_OPEN, LV_SYMBOL_EYE_CLOSE};

    row_name(p, 0, "Filled");
    toggle_button(p, 0, 0, p->button_w, PICO_FILLED, &add);
    row_name(p, 1, "Tonal");
    toggle_button(p, 1, 0, p->button_w, PICO_TONAL, &play);
    row_name(p, 2, "Outlined");
    toggle_button(p, 2, 0, p->button_w, PICO_OUTLINED, &save);
    row_name(p, 3, "Icon buttons");
    toggle_button(p, 3, p->button_h + p->gap, p->button_h, PICO_TONAL, &sound);
    toggle_button(p, 3, 0, p->button_h, PICO_TONAL, &view);
}
