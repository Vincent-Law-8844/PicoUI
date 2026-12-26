#include "sim_input.h"
#include "settings.h"

static int clicks;

static void clicked(lv_event_t *event)
{
    (void)event;
    ++clicks;
}

static void wheel(int y, float precise, Uint32 direction)
{
    SDL_Event event = {0};
    event.type = SDL_MOUSEWHEEL;
    event.wheel.windowID = window_id;
    event.wheel.y = y;
    event.wheel.direction = direction;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    event.wheel.preciseY = precise;
#endif
    /* sdl2-compat reconstructs preciseY from integer y on SDL_PushEvent. */
    if (precise != 0) sim_wheel_watch((void *)(uintptr_t)window_id, &event);
    else CHECK(SDL_PushEvent(&event) == 1);
    advance(2);
}

static lv_obj_t *page(lv_obj_t *screen)
{
    lv_obj_t *list = lv_obj_create(screen);
    lv_obj_set_size(list, 320, 480);
    lv_obj_set_scroll_dir(list, LV_DIR_VER);
    lv_obj_t *row = lv_button_create(list);
    lv_obj_set_size(row, 260, 60);
    lv_obj_add_event_cb(row, clicked, LV_EVENT_CLICKED, NULL);
    lv_obj_t *slider = lv_slider_create(list);
    lv_obj_set_pos(slider, 20, 210);
    lv_slider_set_value(slider, 42, LV_ANIM_OFF);
    lv_obj_set_y(lv_label_create(list), 1000);
    advance(3);
    return list;
}

int main(void)
{
    lv_obj_t *screen = sim_init(320, 480);
    lv_obj_t *list = page(screen);
    int32_t bottom = lv_obj_get_scroll_bottom(list);
    CHECK(bottom > 0);
    wheel(-1, 0, SDL_MOUSEWHEEL_NORMAL);
    int32_t step = lv_obj_get_scroll_y(list);
    CHECK(step > 0 && step < bottom);
    wheel(-1, 0, SDL_MOUSEWHEEL_FLIPPED);
    CHECK(lv_obj_get_scroll_y(list) == 0);
#if SDL_VERSION_ATLEAST(2, 0, 18)
    for (int i = 0; i < 64; ++i) wheel(0, -1.0f / 64, SDL_MOUSEWHEEL_NORMAL);
    CHECK(lv_obj_get_scroll_y(list) == step);
#endif
    wheel(-100, 0, SDL_MOUSEWHEEL_NORMAL);
    CHECK(lv_obj_get_scroll_y(list) == bottom);
    wheel(100, 0, SDL_MOUSEWHEEL_NORMAL);
    CHECK(lv_obj_get_scroll_y(list) == 0);
    CHECK(clicks == 0);
    lv_obj_t *button = find_widget(screen, &lv_button_class, NULL);
    CHECK(button);
    tap(button);
    CHECK(clicks == 1);
    lv_obj_t *slider = find_widget(screen, &lv_slider_class, NULL);
    CHECK(slider && lv_slider_get_value(slider) == 42);
    lv_area_t a;
    lv_obj_get_coords(slider, &a);
    drag(a.x1 + 2, a.x2 - 2, (a.y1 + a.y2) / 2);
    int32_t value = lv_slider_get_value(slider);
    CHECK(value > 42);
    wheel(-1, 0, SDL_MOUSEWHEEL_NORMAL);
    CHECK(lv_slider_get_value(slider) == value);
    CHECK(lv_obj_get_scroll_y(list) == step);

    lv_obj_delete(list);
    CHECK(settings_create(screen, SETTINGS_HOME));
    advance(3);
    CHECK(find_widget(screen, &lv_label_class, "Wi-Fi"));
    wheel(-100, 0, SDL_MOUSEWHEEL_NORMAL);
    CHECK(find_widget(screen, &lv_label_class, "About device"));
    CHECK(!find_widget(screen, &lv_label_class, "Wi-Fi"));
    wheel(100, 0, SDL_MOUSEWHEEL_NORMAL);
    CHECK(find_widget(screen, &lv_label_class, "Wi-Fi"));
    lv_deinit();
    return 0;
}
