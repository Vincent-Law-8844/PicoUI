#include "showcase.h"
#include "pages/page.h"

static const struct {
    const char *name;
    void (*build)(const page_layout_t *);
} pages[SHOWCASE_PAGE_COUNT] = {
    {"Buttons", buttons_page}, {"Selection", selection_page}, {"Levels", levels_page}
};

static struct {
    unsigned index;
    lv_obj_t *title, *number;
    lv_obj_t *cards[SHOWCASE_PAGE_COUNT], *markers[SHOWCASE_PAGE_COUNT];
} gallery;

static lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color)
{
    lv_obj_t *obj = lv_label_create(parent);
    lv_label_set_text(obj, text);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
    return obj;
}

static lv_obj_t *block(lv_obj_t *parent, int w, int h, int radius, uint32_t rgb)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_size(obj, w, h);
    lv_obj_set_style_radius(obj, radius, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(rgb), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    return obj;
}

enum { ROWS = 4 };

int row_center(const page_layout_t *p, int row)
{
    return (2 * row + 1) * p->height / (2 * ROWS);
}

void row_name(const page_layout_t *p, int row, const char *name)
{
    lv_obj_t *text = lv_label_create(p->card);
    lv_label_set_text(text, name);
    lv_obj_align(text, LV_ALIGN_LEFT_MID, p->inset, row_center(p, row) - p->height / 2);
}

void place_control(const page_layout_t *p, lv_obj_t *obj, int row, int offset)
{
    lv_obj_align(obj, LV_ALIGN_RIGHT_MID, -p->inset - offset, row_center(p, row) - p->height / 2);
}

lv_obj_t *row_button(const page_layout_t *p, int row, int offset, int width,
                     pico_button_kind_t kind, const char *text)
{
    lv_obj_t *btn = pico_button(p->card, kind, text);
    lv_obj_set_size(btn, width, p->button_h);
    place_control(p, btn, row, offset);
    return btn;
}

static void show(unsigned index)
{
    gallery.index = index;
    lv_label_set_text(gallery.title, pages[index].name);
    lv_label_set_text_fmt(gallery.number, "0%u / 0%u", index + 1, (unsigned)SHOWCASE_PAGE_COUNT);
    for (unsigned i = 0; i < SHOWCASE_PAGE_COUNT; i++) {
        bool current = i == index;
        lv_obj_set_hidden(gallery.cards[i], !current);
        lv_obj_set_width(gallery.markers[i], current ? 18 : 6);
        lv_obj_set_style_bg_color(gallery.markers[i], lv_color_hex(
            current ? pico_light.primary : 0xcac5df), 0);
    }
}

unsigned showcase_page(void)
{
    return gallery.index;
}

static void navigate(lv_event_t *e)
{
    bool forward;
    if (lv_event_get_code(e) == LV_EVENT_GESTURE) {
        lv_indev_t *pointer = lv_event_get_indev(e);
        lv_dir_t dir = lv_indev_get_gesture_dir(pointer);
        if (dir != LV_DIR_LEFT && dir != LV_DIR_RIGHT) return;
        /* Do not also activate a button on release after a horizontal swipe. */
        lv_indev_wait_release(pointer);
        forward = dir == LV_DIR_LEFT;
    } else {
        forward = lv_event_get_user_data(e) != NULL;
    }
    unsigned delta = forward ? 1 : SHOWCASE_PAGE_COUNT - 1;
    show((gallery.index + delta) % SHOWCASE_PAGE_COUNT);
}

static void header(lv_obj_t *screen, int pad, int top, bool compact)
{
    int y = compact ? 6 : 15;
    for (int i = 0; i < 4; i++) {
        lv_obj_t *tile = block(screen, 6, 6, 2, i == 1 ? pico_light.accent : pico_light.primary);
        lv_obj_set_pos(tile, pad + 2 + (i % 2) * 8, y + (i / 2) * 8);
    }
    lv_obj_t *brand = label(screen, "PicoUI", &lv_font_montserrat_12, pico_light.primary);
    lv_obj_set_pos(brand, pad + 23, y);
    gallery.number = label(screen, "", &lv_font_montserrat_12, pico_light.muted);
    lv_obj_align(gallery.number, LV_ALIGN_TOP_RIGHT, -pad - 2, y);
    gallery.title = label(screen, "", compact ? &lv_font_montserrat_20 : &lv_font_montserrat_24,
                          pico_light.text);
    lv_obj_set_pos(gallery.title, pad + 1, top - (compact ? 27 : 39));
}

static void footer(lv_obj_t *screen, int pad, int height, bool compact)
{
    int h = compact ? 32 : 42;
    int y = (h - height) / 2;
    lv_obj_t *prev = pico_button(screen, PICO_TONAL, LV_SYMBOL_LEFT "  Prev");
    lv_obj_t *next = pico_button(screen, PICO_FILLED, "Next  " LV_SYMBOL_RIGHT);
    lv_obj_set_size(prev, compact ? 74 : 88, h);
    lv_obj_set_size(next, compact ? 74 : 88, h);
    lv_obj_align(prev, LV_ALIGN_BOTTOM_LEFT, pad, y);
    lv_obj_align(next, LV_ALIGN_BOTTOM_RIGHT, -pad, y);
    lv_obj_add_event_cb(prev, navigate, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(next, navigate, LV_EVENT_CLICKED, next);
    for (int i = 0; i < SHOWCASE_PAGE_COUNT; i++) {
        gallery.markers[i] = block(screen, 6, 6, 3, pico_light.primary);
        lv_obj_align(gallery.markers[i], LV_ALIGN_BOTTOM_MID, (i - 1) * 17, (6 - height) / 2);
    }
}

void showcase_create(lv_obj_t *screen, unsigned initial_page)
{
    int width = lv_obj_get_width(screen), height = lv_obj_get_height(screen);
    bool compact = height < 300;
    int pad = width < 300 || compact ? 8 : 16;
    int top = compact ? 52 : (height < 380 ? 76 : 96);
    int bottom = compact ? 42 : (height < 380 ? 58 : 74);
    const lv_font_t *font = width < 300 || compact ? &lv_font_montserrat_12 :
                            (height < 380 ? &lv_font_montserrat_14 : &lv_font_montserrat_16);
    lv_obj_set_scrollable(screen, false);
    lv_obj_set_press_lock(screen, true);
    lv_obj_set_gesture_bubble(screen, false);
    lv_obj_set_style_bg_color(screen, lv_color_hex(pico_light.surface), 0);
    lv_obj_set_style_text_font(screen, font, 0);
    lv_obj_add_event_cb(screen, navigate, LV_EVENT_GESTURE, NULL);
    header(screen, pad, top, compact);
    footer(screen, pad, bottom, width < 300 || compact);

    page_layout_t p = {
        .width = width - 2 * pad, .height = height - top - bottom,
        .inset = width < 300 ? 12 : 18, .gap = width < 300 ? 5 : 8,
        .button_w = width < 300 ? 94 : 118,
        .button_h = LV_MIN(44, (height - top - bottom) / ROWS - 8),
    };
    for (unsigned i = 0; i < SHOWCASE_PAGE_COUNT; ++i) {
        gallery.cards[i] = p.card = pico_card(screen);
        lv_obj_set_size(p.card, p.width, p.height);
        lv_obj_set_pos(p.card, pad, top);
        for (int j = 1; j < ROWS; j++) {
            lv_obj_t *rule = block(p.card, p.width - 2 * p.inset, 1, 0, pico_light.divider);
            lv_obj_set_pos(rule, p.inset, j * p.height / ROWS);
        }
        pages[i].build(&p);
    }
    show(initial_page < SHOWCASE_PAGE_COUNT ? initial_page : 0);
}
