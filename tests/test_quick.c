#include "sim_input.h"
#include "quick_settings.h"
#include "settings.h"

static lv_obj_t *label(const char *text)
{
    lv_obj_t *obj = find_widget(lv_screen_active(), &lv_label_class, text);
    CHECK(obj);
    return obj;
}

/* The page is rebuilt on each tap. Rediscover the grid from its Wi-Fi tile. */
static lv_obj_t *grid(void)
{
    lv_obj_t *tile = label("Wi-Fi");
    while (tile && !lv_obj_is_clickable(tile)) tile = lv_obj_get_parent(tile);
    CHECK(tile);
    lv_obj_t *obj = lv_obj_get_parent(tile);
    CHECK(obj && lv_obj_get_child_count(obj) == QUICK_COUNT);
    return obj;
}

typedef struct { int32_t width, height, radius; } shape_t;

static shape_t shape(lv_obj_t *obj)
{
    return (shape_t){lv_obj_get_width(obj), lv_obj_get_height(obj), lv_obj_get_style_radius(obj, 0)};
}

static void check_shape(lv_obj_t *obj, shape_t initial)
{
    shape_t now = shape(obj);
    CHECK(now.width == initial.width && now.height == initial.height && now.radius == initial.radius);
}

/* On circular shortcuts the tile itself is the icon background. */
static lv_obj_t *icon_base(lv_obj_t *tile)
{
    lv_obj_t *icon = find_widget(tile, &lv_image_class, NULL);
    CHECK(icon);
    return lv_obj_get_parent(icon);
}

static unsigned tile_states(void)
{
    lv_obj_t *tiles = grid();
    unsigned states = 0;
    int circles = 0;
    for (int i = 0; i < QUICK_COUNT; ++i) {
        lv_obj_t *tile = lv_obj_get_child(tiles, i);
        CHECK(lv_obj_is_visible(tile) && lv_obj_is_clickable(tile));
        bool on = lv_obj_has_state(tile, LV_STATE_CHECKED);
        if (on) states |= 1u << i;
        if (find_widget(tile, &lv_label_class, NULL)) {
            CHECK(find_widget(tile, &lv_label_class, on ? "On" : "Off"));
        } else {
            CHECK(find_widget(tile, &lv_image_class, NULL));
            CHECK(lv_obj_get_width(tile) == lv_obj_get_height(tile));
            CHECK(lv_obj_get_style_radius(tile, 0) >= lv_obj_get_width(tile) / 2);
            ++circles;
        }
    }
    CHECK(circles == 4);
    return states;
}

int main(void)
{
    lv_obj_t *screen = sim_init(320, 480);
    CHECK(!strcmp(settings_page_name(SETTINGS_QUICK), "quick"));
    CHECK(settings_create(screen, SETTINGS_QUICK));
    advance(24);
    label("Quick settings");

    /* All nine shortcuts, including the four unnamed ones, toggle independently. */
    unsigned initial = tile_states();
    for (int i = 0; i < QUICK_COUNT; ++i) {
        lv_obj_t *tile = lv_obj_get_child(grid(), i);
        shape_t outer = shape(tile), base = shape(icon_base(tile));
        for (int step = 0; step < 2; ++step) {
            tap(tile);
            CHECK(tile_states() == (step == 0 ? initial ^ (1u << i) : initial));
            tile = lv_obj_get_child(grid(), i);
            check_shape(tile, outer);
            check_shape(icon_base(tile), base);
        }
    }

    /* A change travels from the shortcut to the home summary and detail switch,
     * then the switch restores the same shortcut state. */
    tap(label("Wi-Fi"));
    drag(30, 30, 28);
    lv_obj_t *wifi = label("Wi-Fi");
    CHECK(find_widget(lv_obj_get_parent(wifi), &lv_label_class, "Off"));
    tap(wifi);
    lv_obj_t *sw = find_widget(screen, &lv_switch_class, NULL);
    CHECK(sw && !lv_obj_has_state(sw, LV_STATE_CHECKED));
    tap(sw);
    drag(30, 30, 28);
    tap(label("Quick settings"));
    CHECK(tile_states() == initial);
    lv_deinit();
    return 0;
}
